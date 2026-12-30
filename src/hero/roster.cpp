#include "../core/game.h"
using namespace std;
void Game::ask(int who, string title, vector<Option> options) {
    if (options.empty())
        return;
    if (pending.empty())
        restoreActor = actor;
    pending.push_front({who, title, std::move(options)});
    actor = who;
}
// 查看者确认之前，只保留本次展示的快照。记录、拿牌和洗牌都在确认后执行。
void Game::showToOpponent(int owner, Cards cards, string title, Task next, bool hand) {
    int viewer = 1 - owner;
    ask(viewer, title, {{"确定", [=] {
        json entry = {{"seat", owner}, {"title", title}};
        string line = p[owner].name + "  " + title;
        if (hand) {
            // 双棍突击的手牌只在本回合对侦察者可见，不能放进双方共享的记录。
            revealedTo = viewer;
            revealedHand = cards;
            entry["scouted"] = true;
            line += "  " + to_string(cards.size()) + " 张";
        } else {
            entry["shown"] = cards;
            for (int id : cards) line += "  " + cardInfo(heroes[owner], id).name;
        }
        note(line);
        history.front().push_back(std::move(entry));
        if (next) next();
    }}});
    pending.front().shownBy = owner;
    pending.front().previewCards = std::move(cards);
}
void Game::resume() {
    auto &attack = exchange.incoming[1 - active];
    if (attack.boltBonus >= 0)
        attack.syncBolts(countStatus(active, "bolt"));
    if (phase >= Attack && phase <= Final)
        attack.syncTarget(countStatus(1 - active, "target"));
    if (phase == Final) attack.shadowed = shadowsProtect(1 - active);
    syncParry();
    syncRecoil();
    syncVines();
    // 防护、独立伤害和由此触发的动能爆发全部结束，才能继续原先的技能或维护。
    while (phase != Over && !spinning && !rollDone && !protecting && bursts.empty()) {
        if (!sideHits.empty()) {
            auto [target, damage] = sideHits.front();
            sideHits.pop_front();
            protecting = true;
            protectSideHit(target, damage);
        } else if (!continuations.empty()) {
            auto next = std::move(continuations.front());
            continuations.pop_front();
            next();
        } else
            break;
    }
    if(phase!=Over && !spinning && !rollDone && !protecting && pending.empty() && !suspendedRolls.empty()){
        restoreRoll();
    }
    if (phase == Over) {
        suspendedRolls.clear();
        pending.clear();
        replies.clear();
        maintaining = false;
        sideHits.clear();
        continuations.clear();
        protecting = false;
        spinning = 0;
        rollDone = nullptr;
        return;
    }
    // 效果骰停下后仍在结算中，原先的选择、响应和弃牌暂时挂起。
    if (rollDone && !spinning)
        return;
    if (!spinning && phase == Attack && flags[active]["overflowBeam"]) {
        int a = active;
        flags[a]["overflowBeam"] = 0;
        if (!flags[a]["beam"] && countStatus(a, "beam") == 2 && exchange.incoming[1 - a].kind != Kind::Pure)
            ask(a, "光束已满 · 先花费旧光束？", {{"保留现有光束", [] {}}, {"掷二选一并补充", [=] {
                                                                               beam(a, false);
                                                                               add(a, "beam");
                                                                           }}});
    }
    for (int i : {active,1-active})
        if (!spinning && !rollDone && pending.empty() && !protecting && flags[i]["excessAdvantage"])
            advantageOverflow(i);
    for(int i:{active,1-active})
        if(!spinning && !rollDone && pending.empty() && !protecting && flags[i]["excessBlood"])
            bloodOverflow(i);
    if (!spinning && pending.empty() && continuations.empty() && !protecting) {
        for (int i : {0, 1}) {
            auto &cards = resolvingCards[i];
            pile[i].discarded.insert(pile[i].discarded.end(), cards.begin(), cards.end());
            cards.clear();
        }
    }
    if (inReply())
        actor = replies.back().seat;
    if (!rollDone && !pending.empty())
        actor = pending.front().who;
    if (spinning) {
        resumeActor = actor;
        actor = roller;
        stopped = 0;
        for (int i = 0; i < int(faces.size()); i++)
            if (spinning & (1 << i))
                faces[i] = 0;
    }
}
void Game::rollFor(int i, int count, string name, function<void(Cards)> done) {
    beforeRoll = {faces, roller, actor, passes};
    effectDice.clear();
    faces.assign(count, 0);
    roller = actor = i;
    passes = held = 0;
    spinning = (1 << count) - 1;
    effectName = name.empty() ? "效果判定" : std::move(name);
    effectReroll = singleReroll = rerollChi = false;
    limitedReroll=0;
    rollDone = std::move(done);
}
void Game::restoreRoll(){
    auto restore=std::move(suspendedRolls.back());
    suspendedRolls.pop_back();
    restore();
}
void Game::suspendRoll(){
    // 连同外层的伤害防护、待选项和回调一起挂起，避免内层响应提前消耗它们。
    suspendedRolls.push_back([this, saved=std::move(beforeRoll), dice=std::move(faces), seat=roller,
        finish=std::move(rollDone), title=std::move(effectName), card=rollingCard,
        retry=effectReroll, single=singleReroll, chi=rerollChi, limit=limitedReroll,
        choices=std::move(pending), restore=restoreActor, guards=protecting, damage=sideBase,
        hits=std::move(sideHits), tasks=std::move(continuations)]() mutable {
        beforeRoll=std::move(saved);faces=std::move(dice);roller=actor=seat;passes=0;
        rollDone=std::move(finish);effectName=std::move(title);rollingCard=card;
        effectReroll=retry;singleReroll=single;rerollChi=chi;limitedReroll=limit;
        pending=std::move(choices);restoreActor=restore;protecting=guards;sideBase=damage;
        sideHits=std::move(hits);continuations=std::move(tasks);
        effectDice.clear();
    });
    rollDone=nullptr;effectName.clear();rollingCard=0;restoreActor=-1;
    pending.clear();sideHits.clear();continuations.clear();protecting=false;sideBase=0;
    effectReroll=singleReroll=rerollChi=false;limitedReroll=0;
}
// 所有瞬时牌共用同一时机判断，费用、目标和前置条件仍由各牌检查。
vector<Move> Game::effectMoves() {
    vector<Move> out;
    if (canPlay(actor))
        for (int id : pile[actor].hand)
            if (isInstant(heroes[actor],id) || (heroes[actor]==Gunslinger && id==29 && effectName=="重新装弹") ||
                (rollPhase() && editsDie(heroes[actor], id)))
                cardOptions(id, out);
    actions.clear();
    witchActions(actor);
    churchTax(actor);
    santaActions(actor);
    vampireActions(actor);
    flightActions(actor);
    purifyAction(actor);
    artificerActions(actor);
    huntressActions(actor);
    tacticianActions(actor);
    treantActions(actor);
    for (int k = 0; k < int(actions.size()); ++k)
        out.push_back({-6, actions[k].first, k});
    if (effectReroll && !passes && actor == roller && (!rerollChi || countStatus(actor,"chi"))) {
        if (limitedReroll) rerollChoices(out,limitedReroll);
        else if (singleReroll) {
            for (int k = 0; k < int(faces.size()); ++k)
                out.push_back({-1, rerollChi ? "花费 1 气重投这一颗" : "重投这一颗", k});
        } else out.push_back({-1, "重投未锁定骰子"});
    }
    out.push_back({0, passes ? "结束响应" : rollingCard ? "确认卡牌骰" : "确认效果骰"});
    return out;
}
void Game::completeRoll() {
    auto done = std::move(rollDone);
    rollDone = nullptr;
    effectName.clear();
    effectReroll = singleReroll = rerollChi = false;
    limitedReroll=0;
    effectDice = faces;
    effectRoller = roller;
    faces = std::move(beforeRoll.faces);
    roller = beforeRoll.roller;
    actor = beforeRoll.actor;
    passes = beforeRoll.passes;
    // 还原原骰池后才执行技能，回调可以继续发起下一次独立投掷。
    done(effectDice);
}
void Game::afterDamage(Task done) {
    if (!done || phase == Over)
        return;
    if (protecting || !sideHits.empty() || !bursts.empty())
        continuations.push_back(std::move(done));
    else
        done();
}
void Game::independent(int target, int damage, Task done) {
    if (damage > 0 && shadowsProtect(target)) {
        note("暗影 · 免受 "+to_string(damage)+" 点附属伤害");
        damage=0;
    }
    if (damage > 0 && phase != Over) {
        vector<Option> cards;
        if (!ultimate)
            protectCardOptions(target, damage, 0, 0, cards, [](int, int, int) {});
        if (!ultimate && !stunned(target) && (!cards.empty() || countStatus(target, suit) || countStatus(target, "agile") ||
                          protecting || !sideHits.empty() || !bursts.empty()))
            sideHits.push_back({target, damage});
        else
            hitNow(target, damage);
    }
    afterDamage(std::move(done));
}
void Game::protectSideHit(int target, int damage, int halves) {
    sideBase = damage;
    protectSideHitImpl(target, damage, halves, 0);
}
void Game::protectSideHitImpl(int target, int damage, int halves, int agileDie) {
    int n = max(0, damage - halves * ((damage + 1) / 2));
    if (n == 0) {
        hitNow(target, damage, halves);
        return;
    }
    vector<Option> opts = {{"承受 " + to_string(n) + " 点", [=] { hitNow(target, damage, halves); }}};
    auto retry = [=] { protectSideHitImpl(target, damage, halves, agileDie); };
    if (countStatus(target, suit))
        opts.push_back({"振金战甲 · 防止 3 点", [=] {
                            contestProtection(
                                target, suit,
                                [=] {
                                    p[target].lostStatus(suit, 1);
                                    protectSideHitImpl(target, max(0, damage - 3), halves, agileDie);
                                },
                                retry);
                        }});
    if (countStatus(target, "agile"))
        opts.push_back({"敏捷 · 投骰尝试减半", [=] {
                            contestProtection(
                                target, "agile",
                                [=] {
                                    p[target].lostStatus("agile", 1);
                                    rollFor(target, 1, "敏捷", [=](Cards result) {
                                        protectSideHitImpl(target, damage, halves + (result[0] <= 3),
                                                           result[0]);
                                    });
                                },
                                retry);
                        }});
    for (size_t k = 1; k < opts.size(); ++k) {
        auto &choice = opts[k];
        bool armor = k == 1 && countStatus(target, suit);
        choice.spend = armor ? suit : "agile";
        choice.quantity = 1;
        choice.prevent = armor ? 3 : 0;
        choice.damage = damage;
        choice.halves = halves;
    }
    protectCardOptions(target, damage, halves, agileDie, opts,
                       [=](int d, int h, int die) { protectSideHitImpl(target, d, h, die); });
    if (opts.size() == 1)
        return hitNow(target, damage, halves);
    ask(target, "独立伤害 · " + to_string(n) + " 点", opts);
}
void Game::hitNow(int target, int damage, int halves) {
    Hit direct{max(sideBase, damage), Kind::Collateral, false};
    direct.block(direct.amount - damage, "抵挡");
    sideBase = 0;
    protecting = false;
    direct.halves = halves;
    if (phase == Over) return;
    int hp = p[target].hp;
    p[target].loseHP(direct.total());
    reportHit(target, hp, direct, 0, "独立伤害");
    if (!direct.total()) return;
    if (!finished() && !ultimate && !stunned(target) && heroes[target] == Panther)
        gain(target, 1);
}
void Game::add(int i, string id, int amount) {
    if (amount <= 0)
        return;
    if(id=="keg" && countStatus(i,id)){
        note(p[i].name+" · 原有炸药桶爆炸，新桶保留");
        independent(i,3);return;
    }
    if (id == energy) {
        gain(i, amount);
        return;
    }
    if (id == "trick") {
        trick(i, amount, i);
        return;
    }
    if (id == "beam") {
        if (countStatus(i, id) == 2 && active == i && !flags[i]["beam"] && !beamTurns[i].empty() &&
            beamTurns[i].front() < turn && (phase == Declare || phase == Attack || phase == Final)) {
            flags[i]["overflowBeam"] = 1;
            return;
        }
        for (int k = 0; k < min(amount, 2 - countStatus(i, id)); ++k)
            beamTurns[i].push_back(turn);
    }
    if (id == "bolt" && active == i && countStatus(i, id) == 4 && !flags[i]["charge"] &&
        (phase == Main || phase == After)) {
        ask(i, "驭电已满 · 获得新标记前抽牌？", {{"保持四枚", [] {}}, {"消耗四枚抽一张", [=] {
                                                                           p[i].lostStatus("bolt", 4);
                                                                           flags[i]["charge"] = 1;
                                                                           draw(i, 1);
                                                                           add(i, id, amount);
                                                                       }}});
        return;
    }
    const int before = countStatus(i, id);
    p[i].gotStatus(id, amount);
    int gained = countStatus(i, id) - before;
    if (id == "bolt" && i == active)
        exchange.incoming[1 - i].syncBolts(countStatus(i, id));
    if(id=="blood" && gained<amount)flags[i]["excessBlood"]+=amount-gained;
    if(id=="advantage" && gained<amount) flags[i]["excessAdvantage"]+=amount-gained;
    if (id=="chi") {
        flags[i]["freshChi"]+=gained;
        if (gained<amount && !protecting && bursts.empty()) chiOverflow(i,amount-gained);
    }
    if (id=="ninjutsu" && amount>gained && i==active && !rollDone &&
        (phase==Attack || phase==Final) && exchange.incoming[1-i].kind!=Kind::Pure) {
        ask(i,"忍术已满 · 先花费一枚再补充？",{
            {"投一骰并补回忍术",[=]{useNinjutsu(i,amount-gained);}},
            {"保留已有忍术",[]{}}
        });
    }
    if (gained > 0 && id == "shadow") flags[i].erase("shadowStart");
    if (gained > 0 && i != active && rollPhase() && phase != Roll)
        inflicted[i][id] += gained;
    if (gained > 0 && tokens.count(id))
        note(p[i].name + " 获得" + tokens.at(id).name + " ×" + to_string(gained));
}
int Game::straight() {
    int run = 0, longest = 0;
    for (int f = 1; f <= 6; f++) {
        run = count(faces.begin(), faces.end(), f) ? run + 1 : 0;
        longest = max(longest, run);
    }
    return longest;
}
void Game::counter(int i, int n) { exchange.incoming[1 - i] = {n, Kind::Normal, false}; }
int Game::defenseCount(int i) {
    if (heroes[i]==Seraph)return 1;
    if (heroes[i]==CursedPirate) return 4+cursed[i];
    if (heroes[i] == Gunslinger) return 1;
    if (heroes[i] == Ninja) return 3;
    if (heroes[i] == ShadowThief)
        return defenseMode || up(i,5) ? 5 : 4;
    if (heroes[i] == Witch || heroes[i] == MoonElf || heroes[i] == Pyromancer)
        return 5;
    if (heroes[i] == Miles)
        return defenseMode ? 2 : 3;
    if (heroes[i] == Panther)
        return 3 + up(i, 7);
    return kits[heroes[i]].defense + up(i, 7);
}
void Game::cardOptions(int id, vector<Move> &out) {
    int a = actor;
    if (heroes[a] == Panther || id <= 18) {
        cardMoves(out, id);
        return;
    }
    if (!rollDone && !bursts.empty() && !isInstant(heroes[a], id)) {
        if (!maintaining && phase >= Roll && phase <= Final && a != bursts.front() && burstTotal() &&
            id == 29 && p[a].cp >= cardInfo(heroes[a], id).cp &&
            ((heroes[a] == Thor && countStatus(a, "bolt") >= 2) ||
             (heroes[a] == Widow && flags[a]["burstAgile"] >= 5)))
            out.push_back({id, "防止爆发伤害"});
        return;
    }
    bool main =
        !maintaining && bursts.empty() && !rollDone && active == a && (phase == Main || phase == After);
    if (canSell())
        out.push_back({id, saleLabel(a), -1});
    auto c = cardInfo(heroes[a], id);
    if (p[a].cp < fee(a, id))
        return;
    if (c.slot >= 0) {
        if ((main || (heroes[a] == Widow && phase >= Roll && phase <= Final)) &&
            canUpgrade(a, id))
            out.push_back({id, "升级"});
        return;
    }
    specialCard(a, id, true, out);
}
bool Game::canPlay(int i) { return !stunned(i) && (!bound[i] || !countStatus(i, "bands")); }
void Game::specialActions(int a) {
    seasonActions(a);
    doctorActions(a);
    lokiActions(a);
    witchActions(a);
    milesActions(a);
    widowActions(a);
    thorActions(a);
    captainActions(a);
}
void Game::heroMoves(vector<Strings> &out) {
    if (heroes[active] == MoonElf) return moonElfMoves(out);
    if (heroes[active] == Pyromancer) return pyromancerMoves(out);
    if (heroes[active] == ShadowThief) return shadowThiefMoves(out);
    if (heroes[active] == Paladin) return paladinMoves(out);
    if (heroes[active] == Monk) return monkMoves(out);
    if (heroes[active] == Ninja) return ninjaMoves(out);
    if (heroes[active] == Treant) return treantMoves(out);
    if (heroes[active] == Gunslinger) return gunslingerMoves(out);
    if (heroes[active] == Samurai) return samuraiMoves(out);
    if (heroes[active] == Tactician) return tacticianMoves(out);
    if (heroes[active] == Huntress) return huntressMoves(out);
    if (heroes[active] == CursedPirate) return cursedPirateMoves(out);
    if (heroes[active] == Artificer) return artificerMoves(out);
    if (heroes[active] == Seraph) return seraphMoves(out);
    if (heroes[active] == VampireLord) return vampireLordMoves(out);
    if (heroes[active] == Santa) return santaMoves(out);
    if (heroes[active] == Krampus) return krampusMoves(out);
    if (heroes[active] == Barbarian) return barbarianMoves(out);
    if (heroes[active] == Doctor)
        return doctorMoves(out);
    if (heroes[active] == Loki)
        return lokiMoves(out);
    if (heroes[active] == Witch)
        return witchMoves(out);
    if (heroes[active] == Miles)
        return milesMoves(out);
    if (heroes[active] == Widow)
        return widowMoves(out);
    if (heroes[active] == Thor)
        return thorMoves(out);
    if (heroes[active] == Captain)
        return captainMoves(out);
}
void Game::heroSkill() {
    if (heroes[active] == MoonElf) return moonElfSkill();
    if (heroes[active] == Pyromancer) return pyromancerSkill();
    if (heroes[active] == ShadowThief) return shadowThiefSkill();
    if (heroes[active] == Paladin) return paladinSkill();
    if (heroes[active] == Monk) return monkSkill();
    if (heroes[active] == Ninja) return ninjaSkill();
    if (heroes[active] == Treant) return treantSkill();
    if (heroes[active] == Gunslinger) return gunslingerSkill();
    if (heroes[active] == Samurai) return samuraiSkill();
    if (heroes[active] == Tactician) return tacticianSkill();
    if (heroes[active] == Huntress) return huntressSkill();
    if (heroes[active] == CursedPirate) return cursedPirateSkill();
    if (heroes[active] == Artificer) return artificerSkill();
    if (heroes[active] == Seraph) return seraphSkill();
    if (heroes[active] == VampireLord) return vampireLordSkill();
    if (heroes[active] == Santa) return santaSkill();
    if (heroes[active] == Krampus) return krampusSkill();
    if (heroes[active] == Barbarian) return barbarianSkill();
    if (heroes[active] == Doctor)
        return doctorSkill();
    if (heroes[active] == Loki)
        return lokiSkill();
    if (heroes[active] == Witch)
        return witchSkill();
    if (heroes[active] == Miles)
        return milesSkill();
    if (heroes[active] == Widow)
        return widowSkill();
    if (heroes[active] == Thor)
        return thorSkill();
    if (heroes[active] == Captain)
        return captainSkill();
}
void Game::defend(int d) {
    if (heroes[d] == MoonElf) return moonElfDefense(d);
    if (heroes[d] == Pyromancer) return pyromancerDefense(d);
    if (heroes[d] == ShadowThief) return shadowThiefDefense(d);
    if (heroes[d] == Paladin) return paladinDefense(d);
    if (heroes[d] == Monk) return monkDefense(d);
    if (heroes[d] == Ninja) return ninjaDefense(d);
    if (heroes[d] == Treant) return treantDefense(d);
    if (heroes[d] == Gunslinger) return gunslingerDefense(d);
    if (heroes[d] == Samurai) return samuraiDefense(d);
    if (heroes[d] == Tactician) return tacticianDefense(d);
    if (heroes[d] == Huntress) return huntressDefense(d);
    if (heroes[d] == CursedPirate) return cursedPirateDefense(d);
    if (heroes[d] == Artificer) return artificerDefense(d);
    if (heroes[d] == Seraph) return seraphDefense(d);
    if (heroes[d] == VampireLord) return vampireLordDefense(d);
    if (heroes[d] == Santa) return santaDefense(d);
    if (heroes[d] == Krampus) return krampusDefense(d);
    if (heroes[d] == Barbarian) return barbarianDefense(d);
    if (heroes[d] == Doctor)
        return doctorDefense(d);
    if (heroes[d] == Loki)
        return lokiDefense(d);
    if (heroes[d] == Witch)
        return witchDefense(d);
    if (heroes[d] == Miles)
        return milesDefense(d);
    if (heroes[d] == Widow)
        return widowDefense(d);
    if (heroes[d] == Thor)
        return thorDefense(d);
    if (heroes[d] == Captain)
        return captainDefense(d);
}
void Game::specialCard(int a, int id, bool options, vector<Move> &out, Move m) {
    if (heroes[a] == MoonElf) return moonElfCard(a, id, options, out, m);
    if (heroes[a] == Pyromancer) return pyromancerCard(a, id, options, out, m);
    if (heroes[a] == ShadowThief) return shadowThiefCard(a, id, options, out, m);
    if (heroes[a] == Paladin) return paladinCard(a, id, options, out, m);
    if (heroes[a] == Monk) return monkCard(a, id, options, out, m);
    if (heroes[a] == Ninja) return ninjaCard(a, id, options, out, m);
    if (heroes[a] == Treant) return treantCard(a, id, options, out, m);
    if (heroes[a] == Gunslinger) return gunslingerCard(a, id, options, out, m);
    if (heroes[a] == Samurai) return samuraiCard(a, id, options, out, m);
    if (heroes[a] == Tactician) return tacticianCard(a, id, options, out, m);
    if (heroes[a] == Huntress) return huntressCard(a, id, options, out, m);
    if (heroes[a] == CursedPirate) return cursedPirateCard(a, id, options, out, m);
    if (heroes[a] == Artificer) return artificerCard(a, id, options, out, m);
    if (heroes[a] == Seraph) return seraphCard(a, id, options, out, m);
    if (heroes[a] == VampireLord) return vampireLordCard(a, id, options, out, m);
    if (heroes[a] == Santa) return santaCard(a, id, options, out, m);
    if (heroes[a] == Krampus) return krampusCard(a, id, options, out, m);
    if (heroes[a] == Barbarian) return barbarianCard(a, id, options, out, m);
    if (heroes[a] == Doctor)
        return doctorCard(a, id, options, out, m);
    if (heroes[a] == Loki)
        return lokiCard(a, id, options, out, m);
    if (heroes[a] == Witch)
        return witchCard(a, id, options, out, m);
    if (heroes[a] == Miles)
        return milesCard(a, id, options, out, m);
    if (heroes[a] == Widow)
        return widowCard(a, id, options, out, m);
    if (heroes[a] == Thor)
        return thorCard(a, id, options, out, m);
    if (heroes[a] == Captain)
        return captainCard(a, id, options, out, m);
}

void Game::beginDefense(int d) {
    foreignDie = -1;
    roller = d;
    faces.clear();
    defRolls = 1 + (heroes[d] == Widow && pile[d].upgrades.size() >= 4) + (heroes[d]==Seraph && tier(d,7)==3);
    defenseMode = 0;
    flags[d]["defended"] = 1;
    flags[d].erase("ninjaRetry");
    stage(Defense, d);
    if (heroes[d] == ShadowThief)
        ask(d,"选择防御能力",
            {{up(d,5)?"暗影防御 · 投五颗":"暗影防御 · 投四颗", [=]{defenseMode=0;},d,"slot5"},
             {"后发制人 · 投五颗", [=]{defenseMode=1;},d,"slot7"}});
    if (heroes[d] == Miles)
        ask(d, "选择防御能力",
            {{"反击 · 投三颗", [=] { defenseMode = 0; }, d, "slot4"},
             {"蜘蛛感应 · 投两颗", [=] { defenseMode = 1; }, d, "slot7"}});
}
void Game::enterRoll() {
    if (phase == Roll || phase == Declare) endRollPenalties();
    endBands();
    int a = active;
    if (countStatus(a, "knockdown")) {
        auto skip = [=] {
            removeOne(a, "knockdown");
            note(p[a].name + " 倒地 · 跳过本次进攻投掷");
            stage(After, a);
        };
        if (p[a].cp < 2) return skip();
        ask(a, "倒地 · 是否支付 2 CP 起身？",
            {{"支付 2 CP 进攻", [=] {
                p[a].spendCP(2);
                removeOne(a, "knockdown");
                enterRoll();
            }}, {"跳过进攻", skip}});
        return;
    }
    beginBands(active);
    foreignDie = -1;
    if (countStatus(active, "twist")) {
        foreignDie = 4;
        p[active].lostStatus("twist", 1);
        note("扭曲现实 · 第五颗使用绯红女巫骰面");
    }
    faces.clear();
    skill.clear();
    roller = active;
    flags[active]["tangledRoll"] = countStatus(active, "entangle");
    flags[active]["tightRoll"]=countStatus(active,"constrict");
    rolls = 3 - flags[active]["tangledRoll"] - flags[active]["tightRoll"];
    flags[active]["attempts"]=0;
    flags[active]["offenseOpen"]=1;
    flags[active]["madeAttack"]=0;
    flags[active]["flying"]=flags[active]["glareHalf"]=0;
    if (rolls < 3) note(p[active].name + " · 本次进攻投掷机会 "+to_string(rolls)+" 次");
    defenseMode = 0;
    for (int i : {0, 1})
        for (auto key : {"sense", "extraSense", "agileRoll", "webSense", "witchDef", "illusionDone",
                         "torpedoBeam", "overflowBeam", "defended", "wardStatus", "newDryad", "vinesAdded", "parry", "recoil", "recoilApplied"})
            flags[i].erase(key);
    stage(Roll, active);
}

Cards Game::natural() const {
    auto v = faces;
    if (foreignDie >= 0 && foreignDie < int(v.size()) && heroes[active] != Witch)
        v.erase(v.begin() + foreignDie);
    return v;
}
