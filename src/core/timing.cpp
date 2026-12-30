#include "game.h"
using namespace std;

// 依据卡框区分瞬时牌与其他行动。瞬时牌一旦开始结算就不再被打断。
bool Game::isInstant(int h, int id) {
    if (id <= 18)
        return id >= 5 && id <= 9;
    if (h >= Barbarian) return cardInfo(h, id).timing == InstantAction;
    switch (h) {
    case Panther:
    case Captain:
    case Miles:
        return id == 31 || id == 32;
    case Widow:
    case Doctor:
        return id == 32;
    case Thor:
        return id >= 31 && id <= 33;
    case Loki:
        return id == 31;
    default:
        return false;
    }
}
int Game::phaseOwner() const {
    if (rollDone) return roller;
    if (!bursts.empty()) return bursts.front();
    if (phase == Defense) return roller;
    return active;
}
bool Game::inReply() const {
    return !rollDone && !replies.empty() && replies.back().burstCount == bursts.size() && phase != Over && !spinning &&
           pending.empty() && !extraCard;
}
vector<Move> Game::interrupts() {
    if (stunned(actor)) return {{0, "允许结算"}};
    vector<Move> out;
    if (canPlay(actor)) {
        for (int id : pile[actor].hand)
            if (isInstant(heroes[actor], id))
                cardOptions(id, out);
        out.erase(remove_if(out.begin(), out.end(), [](const Move &m) { return m.x == -1; }), out.end());
    }
    actions.clear();
    if (!rollDone && bursts.empty())
        specialActions(actor);
    for (int k = 0; k < int(actions.size()); ++k)
        out.push_back({-6, actions[k].first, k});
    if (p[actor].hasStatus(suit) && (bursts.empty() ? phase == Final && exchange.incoming[actor].preventable()
                                                    : actor != bursts.front() && burstTotal()))
        out.push_back({-3, "战甲抵挡 3 点"});
    out.push_back({0, "允许结算"});
    return out;
}
bool Game::offerReply(const Move &m) {
    if (ultimate || rollDone || phase == Over || phase == Discard)
        return false;
    int owner = actor, seat = 1 - actor;
    // 当双方同时行动时，回合方的瞬时行动和状态优先。只有尚未开始的非瞬时行动允许对手插入。
    // 速查表第 16 页：投掷阶段行动牌结算期间不接受插入。投掷中可打出的
    // 黑寡妇升级牌仍属升级牌。瞬时行动互相冲突时才按第 15 页让回合方先行。
    if (m.group > 0 && phase >= Roll && phase <= Final && !isInstant(heroes[owner], m.group) &&
        cardInfo(heroes[owner], m.group).slot < 0)
        return false;
    if (owner == active && (m.group <= 0 || isInstant(heroes[owner], m.group)))
        return false;
    if (!replies.empty() && replies.back().seat == active)
        return false;
    auto saved = std::move(actions);
    actor = seat;
    auto legal = interrupts();
    actor = owner;
    actions = std::move(saved);
    if (legal.size() == 1)
        return false;
    string name = m.group > 0 ? cardInfo(heroes[owner], m.group).name : m.text;
    if (m.group > 0 && m.text != "打出" && m.text != "升级")
        name += " · " + m.text;
    replies.push_back({owner, seat, passes, turn, phase, m, name, bursts.size()});
    actor = seat;
    passes = 0;
    return true;
}
void Game::finishReply() {
    Reply r = std::move(replies.back());
    replies.pop_back();
    if (phase != r.phase || turn != r.turn)
        return;
    actor = r.owner;
    passes = r.savedPasses;
    auto valid = moves();
    // 不能重用旧下标。响应可能移除了原目标，或者改变了该次改骰的合法面。
    for (int i = 0; i < int(valid.size()); ++i) {
        auto &a = valid[i];
        auto &b = r.intent;
        if (a.group != b.group || a.text != b.text)
            continue;
        if (a.group > 0 && (a.x != b.x || (a.y != b.y && b.y < 1000)))
            continue;
        perform(actor, i, 0, true);
        return;
    }
    note(r.name + " · 条件已改变，原操作取消");
    passes = 0;
    actor = inReply() ? replies.back().seat : phaseOwner();
}

void Game::maintain(int i) {
    maintaining = true;
    upkeepDelta[0] = upkeepDelta[1] = 0;
    maintenanceHit[0] = maintenanceHit[1] = {};
    upkeepEffects.clear();
    if(cursed[i])note(p[i].name+" · 咒缚维持损失 4 点生命，不能防止");
    if(countStatus(i,"coin") && heroes[i]!=CursedPirate)upkeepDelta[i]-=countStatus(i,"coin");
    if(countStatus(i,"keg"))upkeepEffects.push_back(10);
    if(heroes[i]==Artificer){
        upkeepEffects.push_back(11);
        if(robot(i,2) || countStatus(i,"synth")>=3)upkeepEffects.push_back(13);
    }
    for(int n=0;n<countStatus(i,"nano");++n)upkeepEffects.push_back(12);
    if (heroes[i]==Gunslinger) add(i,"reload");
    if (heroes[i]==Treant) upkeepEffects.push_back(7);
    if(countStatus(i,"presence"))upkeepDelta[1-i]-=countStatus(i,"presence");
    if (heroes[i]==Huntress && !nyraActive[i]) upkeepEffects.push_back(8);
    for(int k=0;k<countStatus(i,"bleed");++k)upkeepEffects.push_back(9);
    if (countStatus(i, "burn")) upkeepEffects.push_back(4);
    if (countStatus(i, "fire")) upkeepEffects.push_back(5);
    if (countStatus(i, "poison")) upkeepEffects.push_back(6);
    if (countStatus(i, "flare"))
        upkeepEffects.push_back(0);
    if (countStatus(i, "trick"))
        upkeepEffects.push_back(1);
    for (int k = 0; k < countStatus(i, "bomb1"); ++k)
        upkeepEffects.push_back(2);
    for (int k = 0; k < countStatus(i, "bomb2"); ++k)
        upkeepEffects.push_back(3);
    continueMaintenance(i);
}
void Game::continueMaintenance(int i) {
    if (phase == Over)
        return;
    if (upkeepEffects.empty()) {
        finishMaintenance(i);
        return;
    }
    const char *labels[] = {"宇宙光耀", "诡计多端", "定时炸弹 01", "定时炸弹 02", "灼烧", "火焰专精", "中毒", "默默耕耘", "妮拉", "流血", "炸药桶", "收集配件", "纳米爆弹", "布置或引爆纳米爆弹"};
    vector<Option> opts;
    for (int k : set<int>(upkeepEffects.begin(), upkeepEffects.end())) {
        opts.push_back({labels[k], [=] {
                            upkeepEffects.erase(find(upkeepEffects.begin(), upkeepEffects.end(), k));
                            if (k == 0) {
                                upkeepDelta[1 - i] -= countStatus(i, "flare");
                                p[i].lostStatus("flare", 1);
                                continueMaintenance(i);
                            } else if (k == 1)
                                trickRoll(i, 0);
                            else if(k>=11 && k<=13)robotUpkeep(i,k);
                            else if(k==10){
                                if(countStatus(i,"keg"))pirateUpkeep(i);else continueMaintenance(i);
                            }
                            else if (k==8) {
                                if(nyraHP[i]>=5){nyraActive[i]=true;note(p[i].name+" · 妮拉重新激活");}
                                else nyraHealth(i,1);
                                continueMaintenance(i);
                            } else if (k==9) {
                                if(!countStatus(i,"bleed"))return continueMaintenance(i);
                                rollFor(i,1,"流血",[=](Cards v){
                                    if(countStatus(i,"bleed")){
                                        if(v[0]<=4)--upkeepDelta[i];
                                        else removeOne(i,"bleed");
                                    }
                                    continueMaintenance(i);
                                });
                            }
                            else if (k==7)
                                grow(i,1,[=]{continueMaintenance(i);});
                            else if (k >= 4 && k <= 6) {
                                if (k == 6) upkeepDelta[i] -= countStatus(i, "poison");
                                if (k == 4 && countStatus(i, "burn")) upkeepDelta[i] -= 2;
                                if (k == 5) removeOne(i, "fire");
                                continueMaintenance(i);
                            } else
                                defuse(i, k == 2, k == 3);
                        }});
    }
    if (opts.size() == 1)
        opts[0].second();
    else
        ask(i, "维持阶段 · 选择先处理的效果", std::move(opts));
}
void Game::finishMaintenance(int i) {
    // 独立来源已逐次结算。其余伤害与治疗在本阶段末同时生效，再判断胜负、被动和收入。
    auto apply = [=] {
        for (int t : {i, 1 - i}) {
            int hp = p[t].hp;
            int net=upkeepDelta[t]-(t==i && cursed[i]?4:0);
            if(net<0)p[t].loseHP(-net);
            if(net>0)p[t].healHP(net);
            if (maintenanceHit[t].amount)
                reportHit(t, hp, maintenanceHit[t], 0, "维持伤害");
            else if (upkeepDelta[t])
                note(p[t].name + " 维持阶段生命变化 " + to_string(upkeepDelta[t]));
        }
        if (finished())
            return;
        for (int t : {i, 1 - i})
            if (upkeepDelta[t] < 0 && heroes[t] == Panther)
                gain(t, 1);
        afterDamage([=] {
            maintaining = false;
            finalise();
        });
    };
    auto other = [=] { protectUpkeep(1 - i, -upkeepDelta[1 - i], 0, apply); };
    protectUpkeep(i, -upkeepDelta[i], 0, other);
}
void Game::protectUpkeep(int who, int damage, int halves, Task next) {
    int n = max(0, damage - halves * ((damage + 1) / 2));
    auto accept = [=] {
        if (upkeepDelta[who] < 0) {
            Hit hit{-upkeepDelta[who], Kind::Collateral, false};
            hit.block(max(0, hit.amount - max(0, damage)), "抵挡");
            hit.halves = halves;
            maintenanceHit[who] = hit;
            upkeepDelta[who] = -n;
        }
        next();
    };
    if (!n)
        return accept();
    vector<Option> options = {{"承受 " + to_string(n) + " 点", accept}};
    if (countStatus(who, suit))
        options.push_back({"振金战甲 · 防止 3 点", [=] {
                               contestProtection(
                                   who, suit,
                                   [=] {
                                       p[who].lostStatus(suit, 1);
                                       protectUpkeep(who, damage - 3, halves, next);
                                   },
                                   [=] { protectUpkeep(who, damage, halves, next); });
                           }});
    if (countStatus(who, "agile"))
        options.push_back({"敏捷 · 投骰尝试减半", [=] {
                               contestProtection(
                                   who, "agile",
                                   [=] {
                                       p[who].lostStatus("agile", 1);
                                       rollFor(who, 1, "敏捷", [=](Cards d) {
                                           protectUpkeep(who, damage, halves + (d[0] <= 3), next);
                                       });
                                   },
                                   [=] { protectUpkeep(who, damage, halves, next); });
                           }});
    for (size_t k = 1; k < options.size(); ++k) {
        auto &choice = options[k];
        bool armor = k == 1 && countStatus(who, suit);
        choice.spend = armor ? suit : "agile";
        choice.quantity = 1;
        choice.prevent = armor ? 3 : 0;
        choice.damage = damage;
        choice.halves = halves;
    }
    protectCardOptions(who, damage, halves, 0, options,
                       [=](int d, int h, int) { protectUpkeep(who, d, h, next); });
    if (options.size() == 1)
        return accept();
    ask(who, "维持阶段 · 防护 " + to_string(n) + " 点伤害", std::move(options));
}

void Game::contestProtection(int t, string key, Task spend, Task retry) {
    auto &hand = pile[active].hand;
    if (t == active || ultimate || !canPlay(active) || p[active].cp < cost[7] ||
        find(hand.begin(), hand.end(), 7) == hand.end())
        return spend();
    string label = key == suit ? "振金战甲" : tokens.at(key).name;
    ask(active, "对方准备花费" + label, {{"允许结算", spend}, {"拜拜了您内 · 先移除" + label, [=] {
                                                                   payProtection(active, 7);
                                                                   if (key=="chi") spendChi(t,1);
                                                                   else p[t].lostStatus(key, 1);
                                                                   retry();
                                                               }}});
    auto &remove = pending.front().options.back();
    remove.card = 7;
    remove.cardAction = "移除" + label;
}
void Game::payProtection(int who, int id) {
    auto &b = pile[who];
    auto card = cardInfo(heroes[who], id);
    p[who].spendCP(card.cp);
    b.hand.erase(find(b.hand.begin(), b.hand.end(), id));
    b.discarded.push_back(id);
    played = id;
    lastPlayer = who;
    noteCard(p[who].name + "打出 " + card.name, who, id);
}
void Game::protectCardOptions(int t, int damage, int halves, int die, vector<Option> &opts,
                              function<void(int, int, int)> again) {
    if (ultimate || stunned(t)) return;
    extraProtection(t, damage, halves, die, opts, again);
    if (!canPlay(t)) return;
    const bool orange = !maintaining && phase >= Roll && phase <= Final;
    int heroId = heroes[t];
    for (int id : pile[t].hand) {
        auto c = cardInfo(heroId, id);
        if (c.cp > p[t].cp)
            continue;
        auto prevent = [=, &opts](int n, string key = "", int amount = 0) {
            if (amount && countStatus(t, key) < amount)
                return;
            opts.push_back({c.name + " · 防止 " + to_string(min(n, damage)) + " 点", [=] {
                                payProtection(t, id);
                                if (amount)
                                    p[t].lostStatus(key, amount);
                                again(max(0, damage - n), halves, die);
                            }});
            auto &o = opts.back();
            o.card = id;
            o.cardAction = heroId == Captain && id == 31 ? "花费 " + to_string(amount) + " 光辉" : "打出防护牌";
            o.damage = damage;
            o.halves = halves;
            o.prevent = n;
            o.spend = key;
            o.quantity = amount;
        };
        if (id == 10 && orange)
            prevent(6);
        if (heroId == Panther && id == 31)
            prevent(6, suit, 1);
        if (heroId == Captain && id == 31)
            for (int k = 1; k <= countStatus(t, "light"); k++)
                prevent(3 * k, "light", k);
        if (heroId == Thor && id == 29 && orange)
            prevent(damage, "bolt", 2);
        if (heroId == Widow && id == 29 && orange && die >= 5)
            prevent(damage);
        if (id == 32 && ((heroId == Panther && !countStatus(t, suit) && countStatus(t, energy) >= 2) ||
                         (heroId == Widow && countStatus(t, "agile") < 2) ||
                         (heroId == Captain && countStatus(t, "light") < 2))) {
            opts.push_back({c.name + " · 获得防护", [=] {
                                payProtection(t, id);
                                if (heroId == Panther) {
                                    p[t].lostStatus(energy, 2);
                                    armor(t);
                                } else if (heroId == Widow)
                                    add(t, "agile", 2);
                                else
                                    add(t, "light");
                                again(damage, halves, die);
                            }});
            opts.back().card = id;
            opts.back().cardAction = "获得防护";
        }
    }
}
