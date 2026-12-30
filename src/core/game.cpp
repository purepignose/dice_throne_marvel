#include "game.h"
#include <algorithm>
#include <map>
using namespace std;

Game::Game(int left, int right, unsigned seed) : heroes{left, right}, rng(seed) {
    initListeners();
    loadHeroData("assets/heroes/black_panther.json", hero);
    for (int i = 0; i < 2; i++) {
        auto &b = p[i];
        b.name = i ? "挑战者" : "房主";
        b.hp = hero.b.hp;
        b.max_hp = b.hp + 10;
        b.cp = hero.b.cp;
        b.cp_max = hero.b.cp_max;
        b.limits = hero.se.status_effect;
        for (auto &[key, def] : tokens)
            b.limits[key] = def.cap;
        if (heroes[i] != Panther)
            b.name += " · " + heroName[heroes[i]];
        if(heroes[i]==Krampus){
            dollDeck[i]={0,1,2,3,4,5};
            shuffle(dollDeck[i].begin(),dollDeck[i].end(),rng);
            drawDolls(i,1);
        }
        if(heroes[i]==Artificer)b.setStatus("synth",3);
        if(heroes[i]==CursedPirate){
            b.limits["coin"]=5;b.setStatus("coin",3);
        }
        if (heroes[i] == Widow)
            b.setStatus("covert", 3);
        if (heroes[i] == Thor)
            b.setStatus("hammer", 1);
        int total = heroes[i] == Panther ? 33 : 18 + int(kits[heroes[i]].cards.size());
        for (int id = 1; id <= total; id++)
            if (heroes[i] == Doctor && id == 19)
                book[i].push_back(id);
            else
                pile[i].deck.push_back(id);
        shuffle(pile[i].deck.begin(), pile[i].deck.end(), rng);
        draw(i, 4);
    }
    hpByTurn.push_back({p[0].hp, p[1].hp});
    Cards d;
    do {
        d = dice(2, rng);
    } while (d[0] == d[1]);
    active = actor = d[1] > d[0];
    note("先手骰  " + to_string(d[0]) + " : " + to_string(d[1]) + "   " + p[active].name + "先行");
    note("先手跳过首次收入");
    if(heroes[active]==Gunslinger) add(active,"reload");
    if(heroes[active]==Samurai) add(active,"honor");
}
void Game::note(string line) {
    log.push_front(line);
    ++eventNumber;
    history.push_front(json::array({turn, maintaining ? -1 : int(phase), active}));
    if (log.size() > 120) {
        log.pop_back();
        history.pop_back();
    }
}
void Game::noteCard(string line, int seat, int id) {
    note(line);
    history.front().push_back({{"seat",seat},{"card",id}});
}
void Game::reportHit(int seat, int hp, const Hit &hit, int healing, string type, int collateral) {
    // The survivor pointer now references post-hit HP. Use the saved value
    // so a lethal hit stopped at 1 HP still shows the damage actually dealt.
    int damage = hit.total(hp) + collateral;
    note(p[seat].name + "  " + type + "   " + to_string(damage) + " 点");
    auto detail = hit.breakdown(hp);
    if (collateral) detail += "   附属伤害 +" + to_string(collateral);
    if (healing) detail += "   同时治疗 +" + to_string(healing);
    if(exchange.steal[seat])detail+="   偷取生命 +"+to_string(exchange.steal[seat]);
    if(exchange.steal[1-seat])detail+="   被偷取生命 −"+to_string(exchange.steal[1-seat]);
    history.front().push_back({{"seat", seat}, {"before", hp}, {"after", p[seat].hp},
                               {"absorbed", max(0, hit.amount + collateral - damage)}, {"detail", detail},
                               {"kind", int(hit.kind)}, {"source", type}, {"damage", damage}});
}
void Game::draw(int i, int n) {
    auto &a = pile[i];
    while (n--) {
        if (a.deck.empty()) {
            if (a.discarded.empty())
                break;
            a.deck.swap(a.discarded);
            shuffle(a.deck.begin(), a.deck.end(), rng);
        }
        a.hand.push_back(a.deck.back());
        a.deck.pop_back();
    }
}
void Game::armor(int i) { fireEvent(new GainStatus(&p[i], suit, 1)); }
void Game::gain(int i, int n) {
    if (n <= 0)
        return;
    auto &b = p[i];
    fireEvent(new GainStatus(&b, energy, n));
    if (b.getStatus(energy) < b.limits.at(energy))
        return;
    b.setStatus(energy, 0);
    int before=b.cp;
    fireEvent(new GainCP(&b, 2));
    draw(i, 2);
    bursts.push_back(i);
    note(b.name + "动能爆发  +"+to_string(b.cp-before)+" CP  抽 2 张");
    actor = i;
    passes = 0;
}
void Game::stage(Phase next, int who) {
    if (phase == Over)
        return;
    if (next == After && (phase == Declare || phase == Roll || phase == Extra || phase == Attack)) {
        clearSeal(active);
        int damage=clearVines();
        if (damage) return independent(active,damage,[=]{stage(After,who);});
    }
    if(next==After)closePirateRoll();
    if(phase==Over)return;
    if (next == After || next == Main)
        endBands();
    phase = next;
    actor = bursts.empty() ? who : bursts.front();
    passes = 0;
}
void Game::nextTurn() {
    int poison=countStatus(active,"delayedPoison");
    if (poison) {
        p[active].setStatus("delayedPoison",0);
        note("回合结束 · 慢性中毒 "+to_string(poison*3)+" 点");
        return independent(active,3*poison,[=]{nextTurn();});
    }
    hpByTurn.push_back({p[0].hp, p[1].hp});
    if(heroes[active]==CursedPirate && !cursed[active]){
        if(countStatus(active,"coin"))removeOne(active,"coin");
        else {
            cursed[active]=true;
            note(p[active].name+" · 诅咒金币耗尽，永久翻至咒缚面");
        }
    }
    if (heroes[active]==Samurai && flags[active]["turnAttempts"]<3) add(active,"honor");
    if (flags[active]["shadowStart"]) removeOne(active,"shadow");
    active = 1 - active;
    turn++;
    faces.clear();
    rolls = 0;
    ultimate = false;
    skill.clear();
    stage(Main, active);
    revealedTo = -1;
    flags[0].clear();
    flags[1].clear();
    if (countStatus(active,"shadow")) flags[active]["shadowStart"] = 1;
    maintain(active);
}
void Game::finalise() {
    if (phase == Over)
        return;
    int a = active;
    if (countStatus(a, "concussion")) {
        p[a].lostStatus("concussion", 1);
        note(p[a].name + "  脑震荡 · 跳过收入");
        return;
    }
    const int before = p[a].cp;
    fireEvent(new GainCP(&p[a], 1));
    if (countStatus(a, "foresight")) {
        vector<Option> opts = {{"正常抽牌", [=] { draw(a, 1); }},
                               {"花费 1 枚 · 抽二还一", [=] { foresight(a, 1); }}};
        if (countStatus(a, "foresight") == 3)
            opts.push_back({"花费 3 枚 · 抽三还一", [=] { foresight(a, 3); }});
        ask(a, "收入 · 是否花费预感？", opts);
    } else
        draw(a, 1);
    note(p[a].name + (p[a].cp > before ? "收入  +1 CP" : before==p[a].cp_max?"收入  CP 已满":"收入 · 煤块抵消 1 CP"));
}
bool Game::finished() {
    for (int i:{0,1}) {
        if (!p[i].hp && countStatus(i,"blessing")) {
            p[i].lostStatus("blessing",1);
            p[i].hp=1;
            note(p[i].name+" 神圣祝福 · 生命恢复为 1");
        }
    }
    if (p[0].hp && p[1].hp)
        return false;
    result = p[0].hp == p[1].hp ? "双方平局" : p[p[0].hp ? 0 : 1].name + "获胜";
    bursts.clear();
    stage(Over, active);
    note(result);
    return true;
}
void Game::resolve() {
    if (!bursts.empty()) {
        int target = 1 - bursts.front();
        bursts.pop_front();
        int damage = burstTotal();
        Hit burst{5, Kind::Undefendable, false};
        burst.block(5 - burstDamage, "抵挡");
        burst.halves = burstHalves;
        int hp = p[target].hp;
        burstDamage = 5;
        burstHalves = 0;
        flags[target].erase("burstAgile");
        fireEvent(new DealDamage(nullptr, &p[target], damage, "不可防御"));
        reportHit(target, hp, burst, 0, "爆发伤害");
        if (finished())
            return;
        if (damage && heroes[target] == Panther)
            gain(target, 1);
        stage(phase, phase == Defense ? 1 - active : active);
        return;
    }
    int d = 1 - active;
    if (flags[d]["wardStatus"]) {
        flags[d]["wardStatus"] = 0;
        preventStatus(d);
        if (!pending.empty()) return;
    }
    syncParry();
    syncRecoil();
    syncVines();
    clearVines();
    if (exchange.incoming[d].shadowed) exchange.collateral[d] = 0;
    if (heroes[d]==Huntress && nyraRedirect(d))return;
    for(int i:{active,d})if(flags[i]["bloodHeal"]){
        flags[i]["bloodHeal"]=0;
        int heal=exchange.incoming[1-i].total()+exchange.collateral[1-i];
        exchange.healing[i]+=heal;
        note("鲜血之力 · 按实际伤害治疗 "+to_string(heal)+" 点");
    }
    auto original = exchange;
    int hp[] = {p[0].hp, p[1].hp};
    for (auto &h : exchange.incoming)
        h.settle();
    exchange.apply(p);
    for (int i : {active, 1 - active}) {
        const auto &hit = original.incoming[i];
        if (hit.amount || hit.base > 0 || original.healing[i])
            reportHit(i, hp[i], hit, original.healing[i], hit.attack ? kindName[int(hit.kind)] + "伤害" : "反击伤害", original.collateral[i]);
    }
    if (finished())
        return;
    for (int i : {active, 1 - active}) {
        auto hit = exchange.incoming[i];
        if (heroes[i] == Panther && hit.amount && hit.kind != Kind::Ultimate && !stunned(i))
            gain(i, 1);
    }
    int dealt = exchange.incoming[d].amount;
    exchange = {};
    if (original.reward) original.reward();
    if (heroes[active] == Barbarian && dealt >= 8 && flags[d]["defended"] && canPlay(active) &&
        count(pile[active].hand.begin(), pile[active].hand.end(), 32)) {
        int a = active;
        Option use{"头晕目眩 · 施加脑震荡", [=] {
            payProtection(a, 32);
            add(d, "concussion");
            finishAttack();
        }};
        use.showCard(32, "施加脑震荡");
        ask(a, "头晕目眩 · 已造成 " + to_string(dealt) + " 点伤害", {use, {"保留手牌", [=] { finishAttack(); }}});
        return;
    }
    finishAttack();
}
void Game::finishAttack() {
    closePirateRoll();
    if(phase==Over)return;
    endBands();
    ultimate = false;
    int d = 1 - active;
    if (stunned(d)) {
        p[d].lostStatus("stun", 1);
        note("眩晕解除 · 追加进攻投掷");
        enterRoll();
    } else if (flags[active]["comboNow"]) {
        flags[active]["comboNow"] = 0;
        enterRoll();
    } else
        stage(After, active);
}
void Game::advance() {
    if (!bursts.empty()) {
        resolve();
        return;
    }
    int d = 1 - active;
    switch (phase) {
    case Main:
        enterRoll();
        break;
    case Roll:
        endRollPenalties();
        endBands();
        clearSeal(active);
        stage(After, active);
        break;
    case Declare:
        if (changed) {
            skill.clear();
            stage(Roll, active);
        } else {
            checkBlind();
        }
        break;
    case Attack:
        if(!removeAfterReply.empty()){
            removeOne(d,removeAfterReply);
            removeAfterReply.clear();
        }
        clearSeal(active);
        if (stunned(d) || shadowsProtect(d))
            stage(Final, active);
        else if (heroes[d]==Huntress && nyraActive[d] && !ultimate &&
                 exchange.incoming[d].attack && exchange.incoming[d].amount>0)
            nyraChoice(d);
        else if (exchange.incoming[d].canDefend())
            beginDefense(d);
        else if (!ultimate && exchange.incoming[d].attack && exchange.incoming[d].amount > 0 &&
                 countStatus(d, "stealth")) {
            ask(d, "隐形 · 是否发动防御能力？",
                {{"保留隐形", [=] { stage(Final, active); }}, {"消耗隐形防御", [=] {
                                                                   p[d].lostStatus("stealth", 1);
                                                                   beginDefense(d);
                                                               }}});
        } else
            stage(Final, active);
        break;
    case Defense: {
        if (heroes[d] != Panther) {
            stage(Final, active);
            defend(d);
            break;
        }
        int counter = count_if(faces.begin(), faces.end(), [](int n) { return n <= 3; });
        exchange.incoming[active] = {counter, Kind::Normal, false};
        note("巴申卡的荣耀  反击 " + to_string(counter));
        stage(Final, active);
        break;
    }
    case Final:
        resolve();
        break;
    case After:
        if (pile[active].hand.size() > 6)
            stage(Discard, active);
        else
            nextTurn();
        break;
    case Discard:
        nextTurn();
        break;
    default:
        break;
    }
}

vector<Move> Game::moves() {
    vector<Move> out;
    if (phase == Over)
        return out;
    if (spinning) {
        out.push_back({-5, "停骰", spinning});
        return out;
    }
    if (!rollDone && !pending.empty()) {
        int k = 0;
        for (auto &o : pending.front().options)
            out.push_back({-7, o.first, k++});
        return out;
    }
    if (stunned(actor)) return {{0, "眩晕 · 跳过响应"}};
    if (inReply())
        return interrupts();
    if (extraCard) {
        if (heroes[actor]==ShadowThief && extraCard==31) {
            cardMoves(out,11);
            for (auto &m:out) m.group=extraCard;
        } else cardMoves(out, extraCard);
        if (extraCard == 12)
            out.push_back({-4, "结束重投"});
        return out;
    }
    if (rollDone)
        return effectMoves();
    if (canPlay(actor))
        for (int id : pile[actor].hand)
            cardOptions(id, out);
    actions.clear();
    if (phase != Discard && bursts.empty()) {
        if (!ultimate)
            specialActions(actor);
        else if (actor == active && (phase == Attack || phase == Final)) {
            // 已激活的终极只能由进攻方加强，不接受对手响应。
            seasonActions(actor);
            captainActions(actor);
            witchActions(actor);
        }
    }
    if (!bursts.empty() && actor != bursts.front() && burstTotal() && countStatus(actor, "agile")) {
        int a = actor;
        offerCost("agile", 1, "敏捷 · 掷 1–3 防止一半爆发伤害", [=] {
            p[a].lostStatus("agile", 1);
            rollFor(a, 1, "敏捷", [=](Cards v) {
                flags[a]["burstAgile"] = v[0];
                if (v[0] <= 3)
                    ++burstHalves;
            });
        });
    }
    if (!bursts.empty() && !ultimate) seasonActions(actor);
    int ai = 0;
    for (auto &action : actions)
        out.push_back({-6, action.first, ai++});
    if (!bursts.empty()) {
        if (actor != bursts.front() && p[actor].hasStatus(suit) && burstTotal())
            out.push_back({-3, "战甲抵挡 3 点"});
    } else {
        if (phase == Roll && actor == active && !passes) {
            if (rolls > 0)
                out.push_back({-1, faces.empty() ? "投掷五骰" : "重投未锁定骰子"});
            if (!faces.empty()) {
                int k = 0;
                for (auto &match : matches()) {
                    string name = heroes[active] == Panther ? "豹之反应" : match.at(2);
                    for (auto &sk : hero.sd)
                        if (sk.id == match[0])
                            name = sk.name;
                    if (match[0] == "claw_strike")
                        name += " · " + to_string(2 + stoi(match[1])) + " 爪";
                    if (match[0] == "meteor_strike")
                        name += match[1] == "1" ? " · 小顺" : " · 大顺";
                    out.push_back({-2, name, k++});
                }
            }
        }
        if (phase == Defense && actor == roller && defRolls && !passes)
            out.push_back({-1, faces.empty() ? "投掷防御骰" : "重投防御骰"});
        if (int limit = defenseRerollLimit()) rerollChoices(out, limit);
        if (phase == Defense && faces.empty())
            return out;
        if (phase == Final && p[actor].hasStatus(suit) &&
            exchange.incoming[actor].preventable())
            out.push_back({-3, "战甲抵挡 3 点"});
        if (phase == Discard && pile[active].hand.size() > 6)
            return out;
    }
    if (phase == Roll && !passes && faces.empty() && bursts.empty())
        return out;
    string label = "结束响应";
    if (!passes && bursts.empty()) {
        const string labels[] = {"进入投掷", "放弃进攻", "确认技能", "确认骰面", "继续结算",
                                 "确认防御", "确认伤害", "结束回合", "结束回合"};
        label = labels[phase];
    }
    if (phase == Declare && changed && bursts.empty())
        label = !passes ? "确认改骰" : actor == active ? "重新选择技能" : "结束响应";
    out.push_back({0, label});
    return out;
}

// 摇动时只允许投骰者停骰。直到收到停骰指令才产生随机结果。
bool Game::act(int who, int index, int mask) {
    if (spinning) {
        if (who != actor)
            return false;
        if (index != 0)
            return false;
        activated = false;
        stopped = spinning;
        played = sold = 0;
        declared.clear();
        int count = 0;
        for (int bits = stopped; bits; bits &= bits - 1)
            ++count;
        RollEvent event(&p[roller], count, rng);
        fireEvent(&event, false);
        int n = 0;
        for (int k = 0; k < int(faces.size()); k++)
            if (stopped & (1 << k))
                faces[k] = event.results[n++];
        spinning = 0;
        string line = p[roller].name + "掷出  ";
        for (int f : faces)
            line += to_string(f) + " ";
        note(line);
        actor = resumeActor;
        if (rollDone) {
            actor = roller;
            passes = 0;
        }
        resume();
        return true;
    }
    if (!perform(who, index, mask))
        return false;
    stopped = 0;
    resume();
    return true;
}

bool Game::perform(int who, int index, int mask, bool confirmed) {
    if (who != actor)
        return false;
    auto options = moves();
    if (index < 0 || index >= int(options.size()))
        return false;
    auto m = options[index];
    // Reject a stale hold mask before clearing public animation or announcement state.
    int size = 0;
    if (m.group == -1) {
        size = rollDone ? int(faces.size()) : phase == Roll ? hero.b.dicenum : defenseCount(roller);
        if (m.y>0) mask=((1<<size)-1)^m.x;
        if (rollDone && singleReroll) mask = ((1 << size) - 1) ^ (1 << m.x);
        if (mask < 0 || mask >= (1 << size) - 1 || mask >= (1 << int(faces.size())))
            return false;
    }
    effectDice.clear();
    illusionResult = illusionIndex = -1;
    activated = false;
    spinning = played = sold = held = 0;
    declared.clear();
    if (m.group == 0 && rollDone) {
        if (++passes >= 2 || ultimate || stunned(1 - actor))
            completeRoll();
        else
            actor = 1 - actor;
        return true;
    }
    if (m.group == 0 && inReply()) {
        finishReply();
        return true;
    }
    if (!confirmed && !extraCard && (m.group == -3 || m.group == -6 || (m.group > 0 && m.x != -1)) &&
        offerReply(m))
        return true;
    if (m.group == -7) {
        auto cb = pending.front().options.at(m.x).second;
        pending.pop_front();
        if (pending.empty() && restoreActor >= 0) {
            actor = restoreActor;
            restoreActor = -1;
        }
        cb();
        return true;
    }
    if (m.group == -6) {
        auto cb = actions.at(m.x).second;
        // Save the owner of the interrupted phase before an effect die or an
        // illusion choice records its return seat. The spender is captured in cb.
        passes = 0;
        actor = phaseOwner();
        cb();
        return true;
    }
    if (m.group == 0) {
        if (phase == Discard && bursts.empty()) {
            advance();
            return true;
        }
        if (++passes >= 2 || ultimate || stunned(1 - actor)) {
            passes = 0;
            advance();
        } else
            actor = 1 - actor;
        return true;
    }
    if (m.group == -1) {
        if (rollDone) {
            if (rerollChi) spendChi(actor,1);
            effectReroll = singleReroll = rerollChi = false;
            limitedReroll=0;
        } else if (m.y>0) flags[roller]["ninjaRetry"]=1;
        else if (phase == Roll) {
            --rolls;
            ++flags[active]["attempts"];
            ++flags[active]["turnAttempts"];
        } else
            --defRolls;
        spinning = ((1 << size) - 1) & ~mask;
        held = mask;
        faces.resize(size);

        return true;
    }
    if (m.group == -2) {
        auto key = matches()[m.x];
        skill = key[0];
        sub = stoi(key[1]);
        changed = false;
        declared = announcedSkill = m.text;
        note(p[active].name + "宣告 " + m.text);
        history.front().push_back({{"seat",active},{"skill",skill},{"up",visibleUpgrades(active)},
                                   {"title",m.text}});
        stage(Declare, 1 - active);
        return true;
    }
    if (m.group == -3) {
        fireEvent(new LoseStatus(&p[actor], suit, 1));
        if (bursts.empty())
            exchange.incoming[actor].block(3, "振金战甲");
        else
            burstDamage = max(0, burstDamage - 3);
        note(p[actor].name + "消耗振金战甲");
    } else if (m.group == -4)
        extraCard = 0;
    else {
        // A card breaks the pass chain even when it first rolls an effect die.
        passes = 0;
        play(m);
    }
    if (!extraCard) {
        passes = 0;
        actor = phaseOwner();
    }
    return true;
}

#include "card_block.inc"
#include "forecast.inc"

json Game::view(int who) {
    json j = {{"effectDice", effectDice},
              {"effectRoller", effectRoller},
              {"effectRolling", bool(rollDone)},
              {"effectName", effectName},
              {"effectReroll", effectReroll && (!rerollChi || countStatus(roller,"chi"))},
              {"rerollChi", rerollChi && countStatus(roller,"chi")>0},
              {"singleReroll", singleReroll},
              {"defenseRerollLimit", defenseRerollLimit()},
              {"upkeep", maintaining},
              {"reply", inReply() ? replies.back().name : std::string()},
              {"foreign", !rollDone && !spinning && roller == active &&
                                  (phase == Roll || phase == Declare)
                              ? foreignDie
                              : (spinning && !rollDone && phase == Roll ? foreignDie : -1)},
              {"illusion", illusionResult},
              {"position", illusionIndex},
              {"heroes", heroes},
              {"by", lastPlayer},
              {"question", rollDone || pending.empty() ? std::string() : pending.front().title},
              {"me", who},
              {"actor", actor},
              {"active", active},
              {"turn", turn},
              {"phase", phase},
              {"dice", faces},
              {"spin", spinning},
              {"stopped", stopped},
              {"held", held},
              {"played", played},
              {"declared", declared},
              {"activated", activated},
              {"announcement", announcedSkill},
              {"changed", changed},
              {"passes", passes},
              {"rolls", rollDone ? int(effectReroll && (!rerollChi || countStatus(roller,"chi"))) : phase == Defense ? defRolls : rolls},
              {"log", log},
              {"history", history},
              {"eventNumber", eventNumber},
              {"hammerMoves", hammerMoves},
              {"detonations", detonations},
              {"spellCount", spellCount},
              {"lastSpell", lastSpell},
              {"sold", sold},
              {"ultimate", ultimate},
              {"result", result},
              {"hand", pile[who].hand},
              {"rolling", rollingCard},
              {"extra", !spinning && actor == who ? extraCard : 0},
              {"skill", skill},
              {"burst", !bursts.empty()},
              {"roller", roller},
              {"moves", json::array()}};
    if (phase == Over) {
        j["hpByTurn"] = hpByTurn;
        j["hpByTurn"].push_back({p[0].hp, p[1].hp});
    }
    for (int i = 0; i < 2; i++) {
        auto &b = p[i];
        auto &c = pile[i];
        auto hit = exchange.incoming[i];
        int amount = bursts.empty() ? hit.total() + exchange.collateral[i] : (i == bursts.front() ? 0 : burstTotal());
        if (bursts.empty() && heroes[i]==Huntress && flags[i]["nyraShield"]==1) amount=0;
        if (bursts.empty() && shadowsProtect(i)) amount=0;
        json tray = json::array();
        if(heroes[i]==Krampus)
            for(int k:dolls[i])
                tray.push_back({{"id","doll"+to_string(k)},{"count",1},{"max",1},{"used",bool(flags[i]["usedDolls"]&(1<<k))}});
        if(heroes[i]==Huntress)
            tray.push_back({{"id",nyraActive[i]?"nyra":"nyraDown"},{"count",nyraHP[i]},{"max",7},{"hp",true}});
        std::map<std::string, int> ordered(b.statuses.begin(), b.statuses.end());
        for (const auto &[id, count] : ordered) {
            if (count <= 0)
                continue;
            if (id == "hammer") {
                for (int owner : {0, 1})
                    if (heroes[owner] == Thor && (away[owner] ? 1 - owner : owner) == i)
                        tray.push_back({{"id", id}, {"owner", owner}, {"count", 1}, {"max", 1}});
            } else
                tray.push_back(
                    {{"id", id}, {"count", count}, {"max", b.limits.count(id) ? b.limits.at(id) : 0}});
            if (id=="chi") tray.back()["ready"]=attackChi(i);
        }
        j["players"].push_back({{"name", b.name},
                                {"cursed",cursed[i]},
                                {"book", book[i]},
                                {"bound", bound[i]},
                                {"tray", tray},
                                {"seals", seals[i]},
                                {"hp", b.hp},
                                {"cp", b.cp},
                                {"energy", b.getStatus(energy)},
                                {"cap", b.limits[energy]},
                                {"armor", b.hasStatus(suit)},
                                {"cards", c.hand.size()},
                                {"deck", c.deck.size()},
                                {"used", c.discarded},
                                {"up", visibleUpgrades(i)},
                                {"hit", amount},
                                {"kind", !bursts.empty()                  ? "爆发"
                                         : hit.kind == Kind::Ultimate     ? "终极"
                                         : hit.kind == Kind::Undefendable ? "不可防御"
                                         : hit.kind == Kind::Pure         ? "真实"
                                         : hit.attack                     ? "攻击"
                                                                          : "反击"}});
    }
    // Hover previews use the already played card, even after a second player
    // has played a die modifier. Never look in a private hand for the source.
    if (rollingCard)
        j["effectCard"] = {{"seat", roller}, {"card", rollingCard}};
    if (rollDone)
        for (int seat : {0, 1})
            for (int id : resolvingCards[seat])
                if (cardInfo(heroes[seat], id).name == effectName)
                    j["effectCard"] = {{"seat", seat}, {"card", id}};
    // The name of the pending card is already public. Never enumerate the other hand.
    if (inReply() && replies.back().intent.group > 0)
        j["replyCard"] = {{"seat",replies.back().owner},{"card",replies.back().intent.group}};
    if (revealedTo == who)
        j["intel"] = revealedHand;
    if (!rollDone && !pending.empty()) {
        const auto &d = pending.front();
        if (d.shownBy >= 0) {
            j["reveal"] = {{"seat", d.shownBy}, {"title", d.title}};
            if (actor == who && d.who == who) j["reveal"]["shown"] = d.previewCards;
        } else if (actor == who && d.who == who && !d.previewCards.empty())
            j["choiceCards"] = d.previewCards;
    }
    if (actor == who) {
        vector<Strings> ready;
        set<int> usable;
        for (auto &m : moves()) {
            if (m.group > 0 && m.x != -1)
                usable.insert(m.group);
            json option = {m.group, m.text, m.x, m.y};
            if (m.group == -2) {
                if (ready.empty())
                    ready = matches();
                option.push_back(ready.at(m.x)[0]);
                option.push_back(stoi(ready.at(m.x)[1]));
            }
            // Only attach previews to choices already visible to this player.
            if (m.group == -7 || m.group == -6) {
                const auto &choice = m.group == -7 ? pending.front().options.at(m.x) : actions.at(m.x);
                if (choice.diceMask && m.group == -6) {
                    option.push_back({{"diceMask", choice.diceMask}, {"targetFace", choice.targetFace},
                                      {"status", choice.spend}});
                    if (choice.previewSeat >= 0) {
                        option[4]["seat"] = choice.previewSeat;
                        option[4]["skill"] = choice.skill;
                    }
                } else if (choice.diceMask) {
                    int value = 0;
                    for (int k = 0; k < int(effectDice.size()); ++k)
                        if (choice.diceMask & (1 << k)) value += effectDice[k];
                    option.push_back({{"diceMask", choice.diceMask}, {"value", value}});
                } else if (choice.previewSeat >= 0)
                    option.push_back({{"seat", choice.previewSeat}, {"skill", choice.skill}});
                else if (choice.cardFace || choice.card) {
                    int id = choice.cardFace ? choice.cardFace : choice.card;
                    if(id<0)option.push_back({{"seat",who},{"doll",-id-1},{"cardAction",choice.cardAction}});
                    else option.push_back({{"seat", who}, {"card", id}, {"cardAction", choice.cardAction}});
                }
            } else if ((m.group == 4 || m.group == 7) && m.x >= 0 && m.y >= 1000 && m.y < 2000) {
                const auto &list = seals[m.x];
                if (m.y - 1000 < int(list.size()))
                    option.push_back({{"seat", m.x}, {"skill", next(list.begin(), m.y - 1000)->first}});
            }
            if ((m.group == 1 || m.group == 4 || m.group == 7) && m.x >= 0) {
                if (option.size() == 4) option.push_back(json::object());
                option[4]["targetStatus"] = statusTarget(m.y);
            }
            auto preview = forecast(m);
            if (!preview.empty()) {
                if (option.size() == 4) option.push_back(json::object());
                option[4]["forecast"] = preview;
            }
            j["moves"].push_back(option);
        }
        if (phase != Over)
            for (int id : pile[who].hand)
                if (!usable.count(id))
                    j["cardBlocks"][to_string(id)] = cardBlock(id);
    }
    return j;
}
