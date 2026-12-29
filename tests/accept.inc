// At each real stop in the ability/card matrix, give the acting seat a
// known hand for a read-only legality probe, then restore the original hand.
static void checkEffectWindow(Game &g) {
    assert(g.rollDone && !g.spinning && !g.effectName.empty() && !g.faces.empty());
    int a = g.actor;
    assert(a == (g.roller ^ g.passes) && option(g, 0) >= 0 && option(g, -7) < 0 && option(g, -2) < 0);
    auto seat = g.view(a), other = g.view(1 - a);
    assert(other["moves"].empty() && seat["effectRolling"] && seat["question"] == "");
    for (auto key : {"dice", "roller", "effectName", "effectReroll", "players", "passes"})
        assert(seat.at(key) == other.at(key));
    int cp = g.p[a].cp;
    Cards original = g.pile[a].hand;
    g.p[a].cp = 15;
    g.pile[a].hand = {8, 11, 12, 13, 15, 16, 17};
    bool allowed = g.canPlay(a), orange = allowed && g.rollPhase();
    assert((option(g, 8) >= 0) == allowed);
    assert((option(g, 11) >= 0) == (orange && g.faces.size() >= 2));
    assert((option(g, 12) >= 0) == (orange && a == g.roller));
    assert((option(g, 13) >= 0) == orange);
    assert((option(g, 16) >= 0) == (orange && a != g.roller));
    assert(option(g, 15) < 0 && option(g, 17) < 0);
    g.p[a].cp = cp;
    g.pile[a].hand = std::move(original);
}
static void confirmEffect(Game &g) {
    assert(g.rollDone && !g.spinning && !g.passes);
    int seat = g.roller;
    checkEffectWindow(g);
    assert(g.act(seat, option(g, 0)));
    checkEffectWindow(g);
    assert(g.act(1 - seat, option(g, 0)));
}
void acceptHero(int h) {
    assert(playable(h));
    Game g(h, Panther);
    g.active = g.actor = g.roller = 0;
    g.p[0].cp = 15;
    g.pile[1].hand = {1, 2, 3, 4};
    auto go = [&](int group, int x = -9) {
        auto idx = option(g, group, x);
        assert(idx >= 0 && g.act(g.actor, idx));
    };
    auto countMoves = [&](int group) {
        int n = 0;
        for (auto m : g.moves())
            n += m.group == group;
        return n;
    };
    (void)go;
    (void)countMoves;
    if (h == Captain) {
        g.faces = {1, 1, 1, 1, 1};
        g.phase = Roll;
        go(-2);
        go(0);
        go(0);
        assert(g.exchange.incoming[1].amount == 7 && g.countStatus(0, "flare") == 1);
        g.add(0, "beam");
        assert(!countMoves(-6));
        g.turn++;
        g.add(0, "beam");
        go(-6);
        go(-5);
        confirmEffect(g);
        assert(countMoves(-7) == 2);
        go(-7);
        assert(g.exchange.incoming[1].amount > 7 && g.countStatus(0, "beam") == 1 && !countMoves(-6));
        g.skill = "slot2";
        g.sub = 0;
        g.heroSkill();
        g.exchange.incoming[1].modify(5);
        assert(g.exchange.incoming[1].amount == 4);
        g.faces = {6, 6, 4, 5};
        g.defend(0);
        assert(g.exchange.incoming[1].amount == 2 && g.exchange.incoming[0].blocked == 2);
        g.maintain(0);
        assert(g.p[1].hp == 48 && g.countStatus(0, "flare") == 1);
        g.phase = Main;
        g.pile[0].hand = {2};
        go(2, 0);
        assert(!g.countStatus(0, "flare") && g.countStatus(0, "beam") == 1);
    }
    if (h == Thor) {
        // Force a protection window on the second throw instead of depending on random draws.
        g.pile[1].deck = {10, 3};
        g.gain(1, 7);
        g.hammer(0);
        assert(g.away[0] && g.p[1].hp == 49 && g.bursts.size() == 1 && g.countStatus(1, "hammer") == 1);
        g.resolve();
        g.hammer(0);
        assert(!g.away[0] && g.countStatus(0, "bolt") == 1 && g.p[0].hp == 45);
        g.faces = {1, 2, 3, 4, 5};
        g.phase = Roll;
        assert(countMoves(-2) >= 3);
        g.faces = {4, 5, 6};
        g.defend(0);
        assert(g.exchange.incoming[0].blocked == 4 && g.countStatus(0, "bolt") == 2);
        g.pile[0].upgrades = {19, 20};
        g.skill = "slot0";
        g.sub = 5;
        g.heroSkill();
        g.resume();
        assert(g.actor == 1 && countMoves(-7) == 2);
        assert(g.moves()[1].text.find("下次一定") != string::npos);
        go(-7, 0);
        assert(g.exchange.incoming[1].amount == 8);
        g.skill = "slot1";
        g.sub = 0;
        g.heroSkill();
        g.resume();
        go(-5);
        confirmEffect(g);
        assert(countMoves(-7) == 3);
        go(-7);
        assert(g.phase == Attack);
    }
    if (h == Widow) {
        assert(g.countStatus(0, "covert") == 3);
        g.bomb(0);
        g.tickBombs(1);
        g.bomb(0);
        assert(g.countStatus(1, "bomb1") == 1 && g.countStatus(1, "bomb2") == 1);
        g.tickBombs(1);
        assert(g.countStatus(1, "bomb1") == 1 && g.p[1].hp == 46);
        g.pile[0].deck = {19, 2, 3};
        g.intel(0, true);
        assert(countMoves(-7) == 3 && g.view(1)["moves"].empty());
        go(-7);
        go(-7);
        go(-7);
        assert(g.pile[0].deck.size() == 3);
        g.pile[0].deck = {20, 1, 2, 3};
        int before = g.eventNumber;
        auto held = g.pile[0].hand;
        g.intel(0, true);
        assert(!g.view(1).contains("choiceCards"));
        go(-7, 0);
        assert(g.actor == 1 && g.view(1)["reveal"]["shown"] == json({3, 2, 1}));
        assert(!g.act(0, 0) && g.eventNumber == before && g.view(0)["moves"].empty());
        go(-7);
        assert(g.actor == 0 && g.eventNumber == before + 1 && g.history.front()[3]["shown"] == json({3, 2, 1}));
        go(-7);
        assert(g.actor == 1 && g.view(1)["reveal"]["shown"] == json({20}));
        assert(g.pile[0].hand == held && g.eventNumber == before + 1);
        go(-7);
        assert(g.actor == 0 && g.pile[0].hand.back() == 20 && g.eventNumber == before + 2);
        g.exchange.incoming[0] = {17, Kind::Normal, true};
        g.exchange.incoming[0].halves = 2;
        assert(g.exchange.incoming[0].total() == 0);
        g.pile[0].hand = {19};
        g.phase = Roll;
        go(19, 0);
        assert(g.actor == 0 && g.view(0)["reveal"]["shown"] == g.pile[1].hand);
        assert(!g.view(0).contains("intel") && !g.view(1)["reveal"].contains("shown"));
        go(-7);
        assert(g.view(0).contains("intel") && !g.view(1).contains("intel"));
        auto snapshot = g.view(0)["intel"];
        g.draw(1, 1);
        assert(snapshot == g.view(0)["intel"]);
    }
    if (h == Miles) {
        g.skill = "slot3";
        g.sub = 4;
        g.heroSkill();
        assert(g.exchange.incoming[1].canDefend() && g.p[1].hp == 48);
        g.heroSkill();
        assert(!g.exchange.incoming[1].canDefend() && g.p[1].hp == 46 && g.countStatus(1, "web") == 1);
        g.add(0, "combo");
        g.stage(Final, 0);
        go(-6);
        go(0);
        go(0);
        assert(g.phase == Roll && g.rolls == 3 && g.turn == 1 && g.flags[0]["comboUsed"]);
        g.active = 1;
        g.add(0, "stealth");
        g.startAttack(4, Kind::Pure);
        g.advance();
        go(-7, 1);
        go(-7, 1);
        assert(g.phase == Defense && g.defenseCount(0) == 2);
        g.faces = {6, 3};
        g.advance();
        assert(g.exchange.incoming[0].total() == 2);
        g.add(0, "stealth");
        g.ultimate = true;
        g.startAttack(12, Kind::Ultimate);
        g.advance();
        assert(g.phase == Final && g.pending.empty());
    }
    if (h == Witch) {
        Game b(Panther, Witch);
        b.active = 0;
        b.add(0, "twist");
        b.enterRoll();
        b.faces = {1, 1, 1, 4, 6};
        auto legal = b.matches();
        assert(any_of(legal.begin(), legal.end(), [](auto &m) { return m[0] == "claw_strike"; }));
        b.faces = {6, 6, 6, 6, 6};
        for (auto k : b.matches())
            assert(k[0] != "wakanda_forever");
        b.faces = {1, 2, 3, 4, 5};
        bool straight = false;
        for (auto k : b.matches())
            if (k[0] == "meteor_strike" && k[1] == "2")
                straight = true;
        assert(straight);
        b.enterRoll();
        assert(b.foreignDie == -1);
        g.phase = Roll;
        g.faces = {1, 2, 3, 5, 6};
        g.add(0, "prob");
        assert(countMoves(-6) == 3);
        go(-6);
        assert(g.faces[1] == 1);
        // 两种改法都消耗一枚操控概率，只有双重麻烦 II 可选奇数且本次防御限用一次。
        Game w(Panther, Witch, 321);
        w.active = 0;
        w.pile[0].hand.clear();
        w.pile[1].hand.clear();
        w.pile[1].upgrades.insert(26);
        w.beginDefense(1);
        w.defRolls = 0;
        w.faces = {1, 2, 3, 4, 6};
        w.add(1, "prob", 2);
        auto changes = w.view(1)["moves"];
        set<pair<int, int>> normal;
        int special = 0, oneToSix = -1;
        for (int i = 0; i < int(changes.size()); ++i) {
            if (changes[i][0] != -6) continue;
            auto &meta = changes[i][4];
            if (!meta.contains("skill"))
                normal.emplace(meta["diceMask"].get<int>(), meta["targetFace"].get<int>());
            else {
                assert(meta["skill"] == "slot7" && meta["seat"] == 1);
                ++special;
                if (meta["diceMask"] == 1 && meta["targetFace"] == 6) oneToSix = i;
            }
        }
        assert((normal == set<pair<int, int>>{{2, 1}, {2, 3}, {8, 3}, {8, 5}, {16, 5}}));
        assert(special == 25 && oneToSix >= 0 && w.act(1, oneToSix));
        assert(w.faces[0] == 6 && w.countStatus(1, "prob") == 1);
        changes = w.view(1)["moves"];
        for (auto &m : changes)
            if (m[0] == -6) assert(!m[4].contains("skill"));
        assert(w.act(1, option(w, -6)) && w.faces[0] == 5 && !w.countStatus(1, "prob"));
        g.add(0, "blast", 2);
        g.add(0, "magic");
        g.startAttack(5);
        go(-6);
        assert(g.exchange.incoming[1].amount == 7);
        g.phase = Main;
        go(-6, 1);
        assert(g.actor == 1 && g.view(0)["moves"].empty());
        go(-7, 1);
        assert(g.actor == 0 && g.pile[1].hand.size() == 3);
    }
    if (h == Loki) {
        g.active = 1;
        g.actor = 0;
        g.stage(Final, 0);
        g.exchange.incoming[0] = {9, Kind::Normal, true};
        json publicState;
        for (int k = 0; k < 6; k++) {
            g.p[0].setStatus("illusion", 2);
            g.illusion(0);
            go(-7, k);
            go(-7, 0);
            assert(g.actor == 1 && countMoves(-7) == 4);
            if (k == 0)
                publicState = g.view(1);
            else
                assert(publicState == g.view(1));
            g.pending.clear();
            g.actor = 0;
            g.restoreActor = -1;
        }
        for (int k = 0; k < 2; k++) {
            g.illusion(0);
            go(-7, 0);
            go(-7, 0);
            int events = g.eventNumber;
            go(-7, 0);
            assert(g.eventNumber == events);
            go(-7);
            assert(g.eventNumber == events + 1 && g.log.front().find("幻象揭晓") == 0);
        }
        assert(g.exchange.incoming[0].total() == 0);
        g.seal(0, 1);
        assert(countMoves(-7) >= 5);
        auto choices = g.view(0)["moves"];
        for (const auto &m : choices)
            assert(m.size() == 5 && m[4]["seat"] == 1 && !str(m[4]["skill"]).empty());
        assert(g.view(1)["moves"].empty());
        go(-7);
        assert(g.seals[1].size() == 1);
        assert(g.seals[1].count(str(choices[0][4]["skill"])) == 1);
        g.seals[1]["meteor_strike"] = "流星一击";
        g.pile[1].upgrades.insert(22);
        g.faces = {1, 2, 3, 4, 5};
        for (auto m : g.matches())
            assert(m[0] != "meteor_strike");
        g.clearSeal(1);
        assert(g.matches().size() == 3);
    }
    if (h == Doctor) {
        assert(g.book[0] == Cards{19} && g.p[1].hp == 50);
        g.startAttack(6);
        g.cast(0, 19, false, [] {});
        assert(g.exchange.incoming[1].amount == 7 && g.pile[0].hand.back() == 19);
        g.book[0] = {20};
        g.pile[0].discarded = {22, 26};
        g.cast(0, 20, false, [] {});
        go(-7, 0);
        assert(g.p[1].hp == 47 && countMoves(-7) == 2);
        go(-7, 0);
        assert(g.pile[0].discarded.size() == 3 && g.exchange.incoming[1].amount == 10 && g.book[0].empty());
        g.add(0, "again");
        g.add(0, "bands");
        g.enterRoll();
        g.rolls = 0;
        g.seals[0]["slot0"] = "预兆";
        g.faces = {3, 3, 6, 6, 1};
        assert(!g.canPlay(0) && g.matches().empty());
        go(-6);
        assert(g.rolls == 3 && g.canPlay(0) && g.seals[0].empty());
        g.phase = Main;
        g.pile[0].hand = {21, 22};
        go(21, 0);
        go(-7);
        assert(option(g, 22, 0) < 0 && g.book[0].size() == 1);
        g.foresight(0, 1);
        assert(g.view(1)["moves"].empty());
        go(-7, 0);
    }
    // tests
    for (int i = 0; i < 2; ++i) {
        Game b(h, i ? h : Panther);
        b.independent(0, 2);
        assert(b.p[0].getStatus(energy) == (h == Panther ? 1 : 0));
        for (int k = 0; k < 2400 && b.phase != Over; ++k) {
            int mv = autoMove(b);
            assert(mv >= 0 && b.act(b.actor, mv));
        }
        assert(b.phase == Over);
    }
    sf::RenderTexture rt;
    assert(rt.create(1440, 900));
    Link l;
    UI u(rt, l);
    Game match(h, Panther);
    match.active = match.actor = match.roller = 0;
    match.phase = Roll;
    match.faces = {1, 2, 3, 4, 6};
    match.pile[0].hand = {19, 20, 21, 22, 23, 24};
    l.state = match.view(0);
    u.reduced = true;
    u.frame();
    rt.display();
    assert(rt.getTexture().copyToImage().saveToFile("check-" + folder[h] + ".png"));
    for (int slot = 0; slot < 9; ++slot) {
        if (h == Panther) {
            assert(tilesBP[slot].need[0] && !tilesBP[slot].base.empty());
        } else {
            for (int level : {1, 2, 3}) {
                auto help = abilityHelp(h, slot, level);
                assert(!help.need.empty() && !help.effects.empty() && help.effects.size() <= 4);
            }
        }
        u.skillDetail(slot, 0, true);
        u.skillDetail(slot, 1, false);
    }
    if (h == Thor || h == Doctor) {
        u.frame();
        if (h == Thor)
            l.state["players"][0]["up"] = Cards{20};
        u.skillDetail(h == Thor ? 0 : 8, 0, true);
        rt.display();
        assert(rt.getTexture().copyToImage().saveToFile("check-detail-" + folder[h] + ".png"));
        l.state = match.view(0);
    }
    int lastCard = h == Panther ? 33 : 18 + int(kits[h].cards.size());
    for (int id = 19; id <= lastCard; id++) {
        assert(u.texture(u.card(id)).getSize().x > 0);
        Game test(h, h);
        test.pile[1].hand.clear();
        test.pile[0].hand = {id};
        test.active = test.actor = 0;
        test.p[0].cp = 15;
        assert(option(test, id, -1) >= 0);
        if (cardInfo(h, id).slot >= 0) {
            assert(test.act(0, option(test, id, 0)));
            assert(test.up(0, cardInfo(h, id).slot));
        }
    }
    u.info = 2;
    u.frame();
    u.zoom = 2;
    u.frame();
    u.info = 0;
    u.switchPanel(true);
    u.frame();
    if (h == Doctor) {
        u.info = 12;
        u.switchPanel(false);
        match.book[0] = {19, 20, 22, 23, 26};
        l.state = match.view(0);
        u.frame();
        rt.display();
        assert(rt.getTexture().copyToImage().saveToFile("check-book.png"));
    }
    if (h == Loki) {
        u.info = 0;
        u.switchPanel(false);
        match.active = 1;
        match.stage(Final, 0);
        match.exchange.incoming[0] = {9, Kind::Normal, true};
        match.add(0, "illusion");
        match.illusion(0);
        assert(match.act(0, 0) && match.act(0, 0));
        l.state = match.view(1);
        ++l.rev;
        u.frame();
        rt.display();
        assert(u.info == 11);
        assert(rt.getTexture().copyToImage().saveToFile("check-illusion.png"));
        assert(match.act(1, 0));
        l.state = match.view(1);
        ++l.rev;
        u.frame();
        rt.display();
        assert(l.state["illusion"] == 0 && match.exchange.incoming[0].total() == 4);
        assert(rt.getTexture().copyToImage().saveToFile("check-reveal.png"));
    }
    cout << folder[h] << " rules, mirror, vs Panther, cards, UI passed" << endl;
}

void exerciseCards() {
    int total = 0;
    for (int h = 0; h < 8; h++)
        if (h != Panther) {
            for (int id = 19; id < int(kits[h].cards.size()) + 19; id++) {
                bool used = false;
                for (auto phase : {Main, Roll, Attack, Final, Defense})
                    for (int attacking : {0, 1}) {
                        if (used)
                            break;
                        Game g(h, Panther);
                        g.phase = phase;
                        g.active = attacking;
                        g.roller = phase == Defense ? 1 - attacking : attacking;
                        g.actor = 0;
                        g.pile[1].hand.clear();
                        g.pile[0].hand = {id};
                        g.p[0].cp = 15;
                        g.pile[1].hand = {1, 2, 3, 4};
                        g.p[0].hp = 4;
                        g.faces = {1, 2, 3, 4, 5};
                        g.exchange.incoming[0] = {6, Kind::Normal, true};
                        g.exchange.incoming[1] = {6, Kind::Normal, true};
                        for (auto k : {"light", "prob", "stealth", "bolt", "agile", "trick", "beam"})
                            g.add(0, k, 2);
                        g.flags[0]["throws"] = 2;
                        g.away[0] = true;
                        g.flags[0]["agileRoll"] = 6;
                        g.flags[0]["sense"] = 1;
                        g.defenseMode = 1;
                        auto opts = g.moves();
                        for (int k = 0; k < int(opts.size()); k++)
                            if (opts[k].group == id && opts[k].x != -1) {
                                assert(g.act(0, k));
                                used = true;
                                for (int step = 0;
                                     step < 100 && (g.spinning || g.rollDone || !g.pending.empty()) && g.phase != Over;
                                     step++) {
                                    bool stopping = g.spinning && g.rollDone;
                                    if (g.rollDone && !g.spinning) checkEffectWindow(g);
                                    assert(g.act(g.actor, g.rollDone && !g.spinning ? option(g, 0) : 0));
                                    if (stopping) assert(g.rollDone && !g.spinning && g.actor == g.roller);
                                }
                                assert(!g.spinning && !g.rollDone && g.pending.empty());
                                break;
                            }
                    }
                if (!used) {
                    cerr << "unreachable card " << folder[h] << " #" << id << endl;
                    exit(1);
                }
                total++;
            }
        }
    cout << total << " hero-specific card paths passed" << endl;
}
#include "timing.inc"
#include "abilities.inc"
#include "hero_fix.inc"
#include "spell_fix.inc"
void matrix() {
    auditTiming();
    checkInterrupts();
    exerciseAbilities();
    testHeroFix();
    testSpellFix();
    exerciseCards();
    {
        Game battle(Thor, Panther);
        battle.active = battle.actor = 0;
        battle.pile[0].hand.clear();
        battle.pile[1].hand.clear();
        battle.armor(1);
        battle.hammer(0);
        battle.resume();
        assert(battle.actor == 1 && battle.p[1].hp == 50 && battle.act(1, 1));
        assert(battle.p[1].hp == 50 && !battle.countStatus(1, suit) && battle.away[0]);
        Game cm(Captain, Panther);
        cm.active = cm.actor = 0;
        cm.add(0, "beam");
        cm.add(0, "beam");
        ++cm.turn;
        cm.startAttack(7);
        cm.add(0, "beam");
        cm.resume();
        assert(cm.act(0, 1) && cm.spinning && cm.countStatus(0, "beam") == 2);
        assert(cm.act(0, 0));
        confirmEffect(cm);
        assert(cm.act(0, 0) && cm.exchange.incoming[1].total() > 7);
    }
    int matches = 0;
    for (int a = 0; a < 8; a++)
        for (int b = a; b < 8; b++)
            for (int starter : {0, 1}) {
                Game g(a, b);
                g.active = g.actor = g.roller = starter;
                for (int k = 0; k < 3000 && g.phase != Over; k++) {
                    auto m = g.moves();
                    if (m.empty()) {
                        cerr << "deadlock " << a << " " << b << " phase " << g.phase << " actor " << g.actor
                             << endl;
                        exit(1);
                    }
                    int idx = g.rng() % 3 ? autoMove(g) : int(g.rng() % m.size());
                    if (!g.act(g.actor, idx)) {
                        cerr << "rejected " << a << " " << b << " phase " << g.phase << " move "
                             << m[idx].text << endl;
                        exit(1);
                    }
                    for (int i : {0, 1}) {
                        auto &p = g.pile[i];
                        assert(g.p[i].cp >= 0 && g.p[i].cp <= 15);
                        if (!g.pending.empty() || !g.continuations.empty() || g.spinning || g.phase == Over)
                            continue;
                        size_t actual = p.deck.size() + p.hand.size() + p.discarded.size() +
                                        p.upgrades.size() + g.book[i].size() + g.resolvingCards[i].size() +
                                        (g.rollingCard && i == g.roller);
                        size_t expected = g.heroes[i] == Panther ? 33 : 18 + kits[g.heroes[i]].cards.size();
                        if (actual != expected) {
                            cerr << "card count " << a << " " << b << " seat " << i << " " << actual << "/"
                                 << expected << " last " << m[idx].text << endl;
                            exit(1);
                        }
                    }
                }
                assert(g.phase == Over);
                matches++;
            }
    cout << "36 pairs / " << matches << " games passed" << endl;
}
