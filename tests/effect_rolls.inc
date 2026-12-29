// Exercise the same move lists as the two clients. A die edit must never
// re-select the attack or run the callback while either seat can respond.
static void testEffectRolls() {
    auto act = [](Game &g, int group, int x = -9, int y = -9, int mask = 0) {
        int index = 0;
        for (auto &m : g.moves()) {
            if (m.group == group && (x == -9 || m.x == x) && (y == -9 || m.y == y)) {
                assert(g.act(g.actor, index, mask));
                return;
            }
            ++index;
        }
        cerr << "missing " << group << "/" << x << "/" << y << " phase " << g.phase
             << " seat " << g.actor << " effect " << g.effectName << endl;
        assert(false);
    };
    auto checkSeats = [](Game &g) {
        auto a = g.view(g.actor), b = g.view(1 - g.actor);
        for (auto key : {"actor","roller","phase","dice","spin","players","passes","effectName",
                         "effectReroll","effectRolling","question","changed","history"})
            assert(a.at(key) == b.at(key));
        assert(!a["moves"].empty() && b["moves"].empty() && !b.contains("cardBlocks"));
        assert(!g.act(1 - g.actor, 0));
    };
    for (int a : {0, 1}) for (bool upgraded : {false, true}) {
        Game g(Thor, Thor, 7225 + a);
        int b = 1 - a;
        g.active = g.actor = g.roller = a;
        g.p[a].cp = g.p[b].cp = 8;
        g.pile[a].hand = {28, 12, 15, 17};
        g.pile[b].hand = {13};
        if (upgraded) g.pile[a].upgrades.insert(23);
        g.enterRoll();
        const Cards original = {1, 2, 4, 5, 5};
        g.faces = original;
        g.rolls = 2;
        act(g, -2);
        assert(g.phase == Declare && g.skill == "slot6");
        act(g, 0);
        act(g, 0);
        assert(g.spinning == 31 && g.rollDone && g.roller == a);
        act(g, -5);
        checkSeats(g);
        assert(g.effectReroll == upgraded && (option(g,-1) >= 0) == upgraded);
        assert(option(g, -2) < 0 && option(g, 15) < 0 && option(g, 17) < 0);
        assert(g.p[a].cp == 8 && !g.countStatus(a,"bolt") && !g.away[a] && !g.exchange.incoming[b].amount);
        if (upgraded) {
            Cards first = g.faces;
            assert(!g.act(a, option(g,-1),31) && !g.act(a,option(g,-1),32));
            act(g,-1,-9,-9,21);
            assert(g.spinning == 10 && g.held == 21 && g.rolls == 2 && g.faces[1] == 0 && g.faces[3] == 0);
            act(g,-5);
            for (int k : {0,2,4}) assert(g.faces[k] == first[k]);
            assert(option(g,-1) < 0 && !g.away[a]);
        }
        // Without the opponent's modification, two hammers would move Mjolnir.
        g.faces = {1,1,4,6,6};
        act(g,0);
        assert(g.actor == b && g.passes == 1);
        checkSeats(g);
        act(g,13,1,4);
        assert(g.actor == a && g.passes == 0 && !g.changed && g.rollDone);
        assert(!g.exchange.incoming[b].amount && g.p[a].cp == 8 && !g.away[a]);
        act(g,28,0,5);
        assert(g.faces == Cards({5,4,4,6,6}) && !g.changed);
        checkSeats(g);
        act(g,0);
        assert(g.actor == b && !g.countStatus(a,"bolt") && g.p[a].cp == 7);
        act(g,0);
        assert(g.phase == Attack && g.actor == a && !g.rollDone && g.faces == original && g.rolls == 2);
        assert(g.effectDice == Cards({5,4,4,6,6}) && !g.away[a] && g.p[a].cp == 8);
        assert(g.countStatus(a,"bolt") == 2 && g.exchange.incoming[b].amount == 7 + int(upgraded));
        auto &hit = g.exchange.incoming[b];
        hit.modify(2, "测试增伤");
        hit.block(1, "测试防护");
        int prior = hit.total();
        g.hammer(a);
        auto tray = g.view(a)["players"][b]["tray"];
        assert(tray.size() == 2 && tray[0]["owner"] == 0 && tray[1]["owner"] == 1);
        for (auto &item : tray) assert(item["count"] == 1 && item["id"] == "hammer");
        g.hammer(a);
        assert(hit.total() == prior + 1 && hit.boltBonus == 3);
        g.add(a,"bolt",2);
        assert(hit.total() == prior + 2 && hit.boltBonus == 4 && hit.blocked == 1);
        g.resume();
        assert(hit.total() == prior + 2 && hit.breakdown(50).find("驭电 +4") != string::npos);
    }
    // Play one genuine dice-producing skill of each hero from both seats.
    for (int h = 0; h < 8; ++h) for (int a : {0,1}) {
        int b = 1 - a;
        Game g(a ? Loki : h, a ? h : Loki, 404 + 11*h + a);
        int slot[] = {1,4,1,1,0,6,1,4};
        g.active = g.actor = g.roller = a;
        g.faces = {1,1,3,4,5};
        g.p[a].cp = g.p[b].cp = 9;
        g.pile[a].hand = {12,13,11};
        g.pile[b].hand = {13,16};
        g.stage(Declare,a);
        g.skill = h == Panther ? "jack_of_all_trades" : "slot" + to_string(slot[h]);
        g.announcedSkill = h == Panther ? "多面手" : kits[h].names[slot[h]];
        g.selectskill();
        g.resume();
        assert(g.spinning && g.rollDone);
        act(g,-5);
        checkSeats(g);
        assert(option(g, 12) >= 0 && option(g,13) >= 0 && g.pending.empty());
        int n = g.faces.size();
        assert(n >= 2);
        act(g,12,0);
        assert(g.spinning == 1 && g.extraCard == 12);
        act(g,-5);
        act(g,12,1);
        assert(g.spinning == 2 && !g.extraCard);
        act(g,-5);
        g.faces.assign(n, 2);
        act(g,11,0,3);
        assert(g.extraCard == 11 && option(g,11,0) < 0);
        act(g,11,1,4);
        act(g,0);
        assert(g.actor == b && option(g,16) >= 0 && option(g,13) >= 0);
        act(g,16,0);
        assert(g.spinning == 1 && g.actor == a);
        act(g,-5);
        act(g,0);
        act(g,13,1,3);
        assert(!g.changed && !g.passes && g.actor == a && g.faces[1] == 3);
        checkSeats(g);
        assert(!g.exchange.incoming[b].amount);
        act(g,0);
        act(g,0);
        if (h == Thor) {
            assert(!g.pending.empty() && g.pending.front().title.find("连锁闪电") == 0);
            auto choices = g.view(a).at("moves");
            assert(choices.size() == 3 && choices[0][4]["diceMask"] == 3 && choices[1][4]["diceMask"] == 5);
            int sum = g.effectDice[1] + g.effectDice[2];
            assert(choices[2][4]["diceMask"] == 6 && choices[2][4]["value"] == sum);
            act(g,-7,2);
            assert(g.p[b].hp == 48 && g.exchange.incoming[b].amount == sum);
        }
        if (h == Witch && g.rollDone) {
            assert(g.spinning);
            act(g,-5);
            assert(option(g,13) >= 0);
        }
    }
    {
        Game g(Thor, Witch, 7);
        g.active = g.roller = 0;
        g.startAttack(7);
        g.faces = {1,2,3,4,5};
        g.add(0,"break");
        g.pile[0].hand = {28};
        g.pile[1].hand = {13};
        g.p[0].cp = g.p[1].cp = 5;
        act(g,-6,1); // 第一项为弃牌飞掷妙尔尼尔，第二项为破防
        act(g,-5);
        assert(g.effectName == "破防" && g.faces.size() == 1);
        g.faces = {2};
        act(g,28,0,4);
        act(g,0);
        assert(g.exchange.incoming[1].canDefend());
        act(g,13,0,6);
        confirmEffect(g);
        assert(g.exchange.incoming[1].canDefend() && g.faces == Cards({1,2,3,4,5}));
        g.add(0,"break");
        g.pile[0].hand = {28};
        act(g,-6,1); // 第一项为弃牌飞掷妙尔尼尔，第二项为破防
        act(g,-5);
        g.faces = {1};
        act(g,28,0,5);
        confirmEffect(g);
        assert(g.exchange.incoming[1].kind == Kind::Undefendable);
        g.add(0,"bolt",3);
        assert(g.exchange.incoming[1].amount == 7);
    }
    {
        Game g(Thor, Loki);
        g.active = g.actor = 0;
        g.pile[1].hand.clear();
        g.pile[0].hand = {19,20};
        g.p[0].cp = 3;
        act(g,19,0);
        act(g,20,0);
        assert(g.pile[0].has(19) && g.pile[0].has(20) && g.pile[0].discarded.empty());
        assert(g.visibleUpgrades(0) == Cards({20}) && g.p[0].cp == 1);
        assert(!g.canUpgrade(0,19) && !g.canUpgrade(0,20));
    }
    {
        // Main-phase effect dice accept instant changes, not roll-phase cards.
        Game g(Thor, Witch);
        g.active = g.actor = 0;
        g.p[0].cp = 5;
        g.pile[0].hand = {34,8,13,28};
        g.pile[1].hand.clear();
        act(g,34,0);
        act(g,-5);
        assert(g.view(1)["effectCard"]["card"] == 34 && g.pile[0].discarded.empty());
        g.faces = {5};
        assert(option(g,8) >= 0 && option(g,13) < 0 && option(g,28) < 0);
        act(g,8,0,6);
        assert(!g.countStatus(0,"bolt"));
        confirmEffect(g);
        assert(g.countStatus(0,"bolt") == 2 && g.pile[0].discarded.back() == 34);
    }
    cout << "Both seats: eight heroes, Odin I/II edits, hammer ownership, charge, break, main-phase dice passed" << endl;
}
