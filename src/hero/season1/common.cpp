#include "../../core/game.h"

namespace {
// 牌号是网络与规则使用的稳定标识。实体拼版的顺序和牌号无关。
CardDef upgrade(string name, int cost, int slot, int cell, int tier = 2) {
    return {name + (tier == 3 ? " III" : " II"), cost, slot, cell, Standard, {}, tier};
}
CardDef actionCard(string name, int cost, int cell, CardTiming timing, string detail) {
    return {name, cost, -1, cell, timing, detail};
}
struct FaceCounts {
    int n[7]{}, sum = 0, same = 0;
    explicit FaceCounts(const Cards &v) {
        for (int f : v) {
            if (f < 1 || f > 6) continue;
            same = max(same, ++n[f]);
            sum += f;
        }
    }
    int operator()(int first, int last) const {
        int count = 0;
        for (int i = first; i <= last; ++i) count += n[i];
        return count;
    }
    int operator[](int i) const { return n[i]; }
};
struct SkillList {
    int hero;
    vector<Strings> &out;
    void operator()(int slot, int variant = 0, string label = {}) const {
        out.push_back({"slot" + to_string(slot), to_string(variant),
                       label.empty() ? kits[hero].names.at(slot) : label});
    }
};
} // namespace

// 限量重投选的是要重投的骰子。由房主列出合法子集，不能自行扩大掩码。
void Game::rerollChoices(vector<Move> &out,int limit) {
    for (int mask=1;mask<(1<<int(faces.size()));++mask) {
        int n=0;
        for (int bits=mask;bits;bits&=bits-1) ++n;
        if (n<=limit) out.push_back({-1,"重投所选 · "+to_string(n)+" 颗",mask,limit});
    }
}

// 与反击一同结算。攻击被完全抵消时撤回反噬，已打出的防护牌仍生效。
void Game::syncRecoil() {
    if (phase != Final || heroes[active] != Barbarian) return;
    int &applied = flags[active]["recoilApplied"];
    int damage = exchange.incoming[1 - active].total() ? flags[active]["recoil"] : 0;
    if (applied == damage) return;
    auto &hit = exchange.incoming[active];
    hit.attack = false;
    hit.amount = max(0, hit.amount + damage - applied);
    applied = damage;
}

void Game::removeOne(int seat, const string &key) {
    if (!countStatus(seat, key)) return;
    if (key == "bands") bound[seat] = false;
    if (key == "beam" && !beamTurns[seat].empty()) beamTurns[seat].pop_front();
    if (key == "trick" && !trickOwners[seat].empty()) trickOwners[seat].pop_front();
    if (key == "seal" && !seals[seat].empty()) seals[seat].erase(seals[seat].begin());
    if (key=="chi") spendChi(seat,1);
    else p[seat].lostStatus(key, 1);
    if (inflicted[seat][key] > 0) --inflicted[seat][key];
    string name = key == energy ? "动能" : key == suit ? "振金战甲" : tokens.at(key).name;
    note(p[seat].name + " 移除" + name);
}
void Game::chooseCleanse(int seat, const string &title, bool spendPurify,int chooser,bool spendBlood) {
    vector<Option> opts;
    auto entry = [&](const string &key, const string &name) {
        int cost = spendBlood && key=="blood" ? 2 : (spendPurify && key=="purify");
        if (countStatus(seat,key)<=cost) return;
        opts.push_back({"移除" + name, [=] {
            if(chooser>=0 && chooser!=seat && phase==Attack){
                removeAfterReply=key;
                note("神圣净化 · 攻击修正结束时移除"+name+"，可先花费");
            }else removeOne(seat,key);
        }});
    };
    for (auto &[key, def] : tokens) {
        if (!def.removable) continue;
        if (key == "seal") {
            for (const auto &[ability, label] : seals[seat])
                opts.push_back({"解封 " + label, [=, target = ability] {
                    if (seals[seat].erase(target)) p[seat].lostStatus("seal", 1);
                }, seat, ability});
        } else entry(key, def.name);
    }
    entry(energy, "动能");
    entry(suit, "振金战甲");
    if (opts.empty()) return;
    if (spendPurify) {
        for (auto &o:opts) o.second=[=,remove=o.second]{
            p[seat].lostStatus("purify",1);
            remove();
        };
    }
    if(spendBlood){
        for(auto &o:opts)o.second=[=,remove=o.second]{
            p[seat].lostStatus("blood",2);
            flags[seat]["blood2"]=1;
            remove();
        };
    }
    opts.push_back({"不移除", [] {}});
    ask(chooser<0?seat:chooser, title, std::move(opts));
}
void Game::preventStatus(int seat) {
    vector<Option> opts;
    for (const auto &[key, n] : inflicted[seat]) {
        if (n <= 0 || !countStatus(seat, key) || !negative(key)) continue;
        opts.push_back({"防止" + tokens.at(key).name, [=, id = key] { removeOne(seat, id); resolve(); }});
    }
    if (opts.empty()) return;
    opts.push_back({"不防止", [=] { resolve(); }});
    ask(seat, "皮糙肉厚 · 防止一个即将受到的状态", std::move(opts));
}

void Game::endRollPenalties() {
    if (flags[active]["tightRoll"]) {
        p[active].lostStatus("constrict",1);
        flags[active]["tightRoll"]=0;
    }
    if (flags[active]["tangledRoll"]) {
        p[active].lostStatus("entangle", 1);
        flags[active]["tangledRoll"] = 0;
    }
    p[active].setStatus("blind", 0);
    p[active].setStatus("glare",0);
}
void Game::checkBlind() {
    int a = active;
    bool blind = countStatus(a, "blind"),glare=countStatus(a,"glare");
    endRollPenalties();
    auto activate = [=] {
        activated = true;
        inflicted[0].clear();
        inflicted[1].clear();
        selectskill();
    };
    if (skill == "slot8" || skill == "wakanda_forever") return activate();
    auto dazzle=[=]{
        if(!glare)return activate();
        rollFor(a,1,"眩光",[=](Cards v){
            if(v[0]==1){
                flags[a]["madeAttack"]=1;
                note("眩光 · "+announcedSkill+" 未生效");
                skill.clear();stage(After,a);return;
            }
            flags[a]["glareHalf"]=v[0]<=3;
            activate();
        });
    };
    if(!blind)return dazzle();
    rollFor(a, 1, "致盲", [=](Cards v) {
        if (v[0] <= 2) {
            flags[a]["madeAttack"]=1;
            note("致盲 · " + announcedSkill + " 未生效");
            skill.clear();
            stage(After, a);
        } else dazzle();
    });
}

// 规则书第 14 页：防护和弹反均以固定增减伤之后、减半之前的小计为准。
// 防御骰可能重建反击，后续修正也可能再次改变小计。
void Game::syncParry() {
    int d=1-active;
    if (phase!=Final || !flags[d]["parry"]) return;
    const auto &attack=exchange.incoming[d];
    auto &hit=exchange.incoming[active];
    int n=(attack.all || attack.shadowed) ? 0 : (max(0,attack.amount-attack.blocked)+1)/2;
    hit.attack=false;
    if (hit.base<0) hit.base=hit.amount;
    hit.amount+=n-hit.reflected;
    hit.reflected=n;
}

// 防御能力先投掷。随后可多次尝试闪避，每一颗判定骰都走双方改骰窗口。
void Game::seasonActions(int a) {
    bool burst = !bursts.empty();
    auto &hit=exchange.incoming[a];
    auto &attack=exchange.incoming[1-active];
    bool responding=!burst && (phase==Attack || phase==Defense || phase==Final);
    if (responding && active==a && attack.attack) {
        if (countStatus(a,"ninjutsu") && attack.kind!=Kind::Pure)
            offerCost("ninjutsu",1,"忍术 · 投一骰修正攻击",[=]{useNinjutsu(a);});
        if (countStatus(a,"critical") && attack.base>=5 && attack.kind!=Kind::Pure)
            offerCost("critical",1,"暴击 · 攻击 +4",[=]{
                p[a].lostStatus("critical",1);
                exchange.incoming[1-a].modify(4,"暴击");
            });
        if (phase==Attack && countStatus(a,"accuracy") && attack.canDefend())
            offerCost("accuracy",1,"精准 · 变为不可防御",[=]{
                p[a].lostStatus("accuracy",1);
                exchange.incoming[1-a].kind=Kind::Undefendable;
            });
    }
    if (responding && active!=a && hit.attack && hit.preventable() && countStatus(a,"parry") &&
        !flags[a]["parry"])
        offerCost("parry",1,"弹反 · 反弹伤害小计的一半",[=]{
            p[a].lostStatus("parry",1);
            flags[a]["parry"]=1;
        });
    if (countStatus(a,"guard") && (burst ? a!=bursts.front() && burstTotal()>0 :
        responding && hit.preventable() && hit.total()>0))
        offerCost("guard",1,"守护 · 防止一半伤害",[=]{
            p[a].lostStatus("guard",1);
            if (burst) ++burstHalves;
            else exchange.incoming[a].halve("守护");
        });
    if (attackBoost(a) && countStatus(a,"reload"))
        offerCost("reload",1,"重新装弹 · 增加一骰点数的一半",[=]{spendReload(a);});
    krampusActions(a);
    santaActions(a);
    vampireActions(a);
    flightActions(a);
    artificerActions(a);
    huntressActions(a);
    tacticianActions(a);
    samuraiActions(a);
    treantActions(a);
    monkActions(a);
    churchTax(a);
    bool threatened = burst ? a != bursts.front() && burstTotal() > 0 :
                      phase == Final && exchange.incoming[a].preventable() && exchange.incoming[a].total() > 0;
    if (!burst && a==active && (phase==Attack || phase==Final) && countStatus(a,"sneak") &&
        exchange.incoming[1-a].attack && exchange.incoming[1-a].kind!=Kind::Pure)
        offerCost("sneak",1,"隐匿攻击 · 投一骰追加伤害",[=]{
            p[a].lostStatus("sneak",1);
            rollFor(a,1,"隐匿攻击",[=](Cards v){exchange.incoming[1-a].modify(v[0],"隐匿攻击");});
        });
    if (threatened && countStatus(a,"smoke"))
        offerCost("smoke",1,"烟雾弹 · 投出 1–3 避免伤害",[=]{
            p[a].lostStatus("smoke",1);
            rollFor(a,1,"烟雾弹",[=](Cards v){
                if (v[0]>3) return;
                if (burst) burstDamage=0;
                else exchange.incoming[a].cancel("烟雾弹");
            });
        });
    if (threatened && countStatus(a, "evade"))
        offerCost("evade", 1, "闪避 · 投出 1–2 避免伤害", [=] {
            p[a].lostStatus("evade", 1);
            rollFor(a, 1, "闪避", [=](Cards v) {
                if (v[0] > 2) return;
                if (burst) burstDamage = 0;
                else exchange.incoming[a].cancel("闪避");
            });
        });
}

void Game::extraProtection(int t, int damage, int halves, int die, vector<Option> &opts,
                           function<void(int, int, int)> again) {
    auto retry = [=] { again(damage, halves, die); };
    for (int n=min(damage,countStatus(t,"chi"));n>0;--n) {
        opts.push_back({"气 · 抵挡 "+to_string(n)+" 点",[=]{
            contestProtection(t,"chi",[=]{
                spendChi(t,n);
                again(damage-n,halves,die);
            },retry);
        }});
        auto &o=opts.back();
        o.spend="chi";
        o.quantity=o.prevent=n;
        o.damage=damage;
        o.halves=halves;
    }
    if (countStatus(t,"advantage")>=4 && !countStatus(t,"guard")) {
        opts.push_back({"战术优势 · 获得守护",[=]{
            contestProtection(t,"advantage",[=]{
                if(countStatus(t,"advantage")>=4){p[t].lostStatus("advantage",4);add(t,"guard");}
                retry();
            },retry);
        }});
        opts.back().spend="advantage";
        opts.back().quantity=4;
    }
    if (countStatus(t,"guard")) {
        opts.push_back({"守护 · 防止一半伤害",[=]{
            contestProtection(t,"guard",[=]{
                p[t].lostStatus("guard",1);
                again(damage,halves+1,die);
            },retry);
        }});
        auto &o=opts.back();
        o.spend="guard";
        o.quantity=1;
        o.damage=damage;
        o.halves=halves;
    }
    if (countStatus(t,"smoke")) {
        opts.push_back({"烟雾弹 · 投出 1–3 避免伤害",[=]{
            contestProtection(t,"smoke",[=]{
                p[t].lostStatus("smoke",1);
                rollFor(t,1,"烟雾弹",[=](Cards v){again(v[0]<=3?0:damage,halves,die);});
            },retry);
        }});
        opts.back().spend="smoke";
        opts.back().quantity=1;
    }
    if (countStatus(t, "evade")) {
        opts.push_back({"闪避 · 投出 1–2 避免伤害", [=] {
            contestProtection(t, "evade", [=] {
                p[t].lostStatus("evade", 1);
                rollFor(t, 1, "闪避", [=](Cards v) { again(v[0] <= 2 ? 0 : damage, halves, die); });
            }, retry);
        }});
        opts.back().spend = "evade";
        opts.back().quantity = 1;
    }
    if (!canPlay(t)) return;
    if (heroes[t]==Ninja && !countStatus(t,"smoke") && pile[t].hand.size()>1 &&
        count(pile[t].hand.begin(),pile[t].hand.end(),32)) {
        opts.push_back({"雾隐 · 弃一张手牌获得烟雾弹",[=]{
            payProtection(t,32);
            smokeDiscard(t,[=]{add(t,"smoke");retry();});
        }});
        opts.back().card=32;
        opts.back().cardAction="弃牌获得烟雾弹";
    }
    if (heroes[t]==Monk && countStatus(t,"chi")<p[t].limits["chi"]) {
        for (int id:{29,30}) if (count(pile[t].hand.begin(),pile[t].hand.end(),id) && fee(t,id)<=p[t].cp) {
            int gain=id==29 ? 5 : 2;
            opts.push_back({cardInfo(Monk,id).name+" · 获得 "+to_string(gain)+" 气",[=]{
                payProtection(t,id);
                add(t,"chi",gain);
                retry();
            }});
            opts.back().card=id;
            opts.back().cardAction="获得气";
        }
    }
    if (heroes[t]==ShadowThief && !maintaining && rollPhase() && t!=active && !countStatus(t,"shadow") &&
        p[t].cp>=4 && count(pile[t].hand.begin(),pile[t].hand.end(),29)) {
        opts.push_back({"遁入阴影 · 免受伤害",[=]{
            payProtection(t,29);
            add(t,"shadow");
            again(0,0,die);
        }});
        opts.back().card=29;
        opts.back().cardAction="获得暗影";
    }
    if (heroes[t] == MoonElf && p[t].cp >= 1 && countStatus(t, "evade") < 3 &&
        count(pile[t].hand.begin(), pile[t].hand.end(), 32)) {
        opts.push_back({"闪躲 · 获得闪避", [=] {
            payProtection(t, 32);
            add(t, "evade");
            retry();
        }});
        opts.back().card = 32;
        opts.back().cardAction = "获得闪避";
    }
}
