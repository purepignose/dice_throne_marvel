static void auditTiming() {
    auto play = [](Game &g, int group, int choice = -9) {
        int k = option(g, group, choice);
        assert(k >= 0 && g.act(g.actor, k));
    };
    // 交换房主和英雄，非回合方出瞬时牌时，只有回合方能插入。
    for (int left : {Doctor, Loki}) {
        for (int a : {0, 1}) {
            Game g(left, left == Loki ? Doctor : Loki);
            int b = 1 - a;
            g.active = a;
            g.stage(Main, b);
            g.pile[a].hand = {9};
            g.pile[b].hand = {6};
            g.p[a].cp = g.p[b].cp = 5;
            play(g, 6, 0);
            assert(g.inReply() && g.actor == a && g.view(b)["moves"].empty());
            auto visible=g.view(a);
            assert(visible["replyCard"]["seat"]==b && visible["replyCard"]["card"]==6);
            assert(visible["replyCard"]==g.view(b)["replyCard"]);
            assert(!g.act(b, option(g, 0)));
            play(g, 9, 0);
            assert(g.p[a].cp == 7 && g.actor == a && g.inReply());
            play(g, 0);
            assert(!g.inReply() && g.pile[b].hand.size() == 2);
            assert(!g.view(a).contains("replyCard"));
            assert(g.history.front()[3]["seat"]==b && g.history.front()[3]["card"]==6);
            g.stage(Main, a);
            g.pile[a].hand = {9};
            g.pile[b].hand = {6};
            play(g, 9, 0);
            assert(!g.inReply() && g.p[a].cp == 9);
        }
    }
    // 回合方的移除先于对手花费，目标已失效时不能扣第二次。
    {
        Game g(Doctor, Panther);
        g.active = 0;
        g.stage(Final, 1);
        g.pile[0].hand = {7};
        g.pile[1].hand = {};
        g.armor(1);
        g.exchange.incoming[1] = {6, Kind::Normal, true};
        play(g, -3);
        assert(g.inReply() && g.actor == 0 && g.countStatus(1, suit));
        assert(g.view(1)["moves"].empty());
        play(g, 7, 1);
        play(g, 0);
        assert(!g.inReply() && g.exchange.incoming[1].total() == 6 && !g.countStatus(1, suit));
    }
    // 回合方先花费时，对手不能在中途打断。
    {
        Game g(Panther, Thor);
        g.active = g.actor = 0;
        g.phase = Final;
        g.pile[1].hand = {7};
        g.armor(0);
        g.exchange.incoming[0] = {5, Kind::Normal, false};
        play(g, -3);
        assert(!g.inReply() && g.exchange.incoming[0].total() == 2);
    }
    // 非瞬时牌可以被插入，响应中不能出售、升级或打出主要阶段牌。
    {
        Game g(Panther, Widow);
        g.active = g.actor = 0;
        g.pile[0].hand = {2};
        g.pile[1].hand = {32, 19, 1};
        g.add(1, "agile");
        play(g, 2, 1);
        assert(g.inReply() && g.actor == 1 && option(g, 19) < 0 && option(g, 1) < 0);
        play(g, 32);
        assert(g.countStatus(1, "agile") == 2);
        play(g, 0);
        assert(!g.countStatus(1, "agile") && g.pile[0].hand.empty());
    }
    // 深红系带在双方防御和最后确认期间保持，之后清理。防御中新增封印延至下回合。
    {
        Game g(Doctor, Loki);
        g.active = 0;
        for (int t : {0, 1}) {
            g.add(t, "bands");
            g.pile[t].hand = {9};
        }
        g.enterRoll();
        g.startAttack(5);
        g.advance();
        assert(g.phase == Defense && !g.canPlay(0) && !g.canPlay(1));
        g.faces = {1};
        g.advance();
        assert(g.phase == Final && !g.canPlay(0));
        while (!g.pending.empty())
            play(g, -7, 0);
        assert(!g.seals[0].empty());
        g.resolve();
        assert(g.canPlay(0) && g.canPlay(1) && !g.seals[0].empty());
    }
    {
        Game g(Captain, Loki);
        g.active = g.actor = 0;
        g.pile[0].hand.clear();
        g.pile[1].hand.clear();
        g.add(0, "flare");
        g.trick(0, 1, 1);
        g.maintain(0);
        assert(g.pending.front().options.size() == 2);
        play(g, -7, 0);
        assert(g.p[1].hp == 50 && g.maintaining);
        g.pending.clear();
        g.p[0].hp = g.p[1].hp = 1;
        g.upkeepDelta[0] = -1;
        g.finishMaintenance(0);
        assert(g.phase == Over && g.result == "双方平局");
    }
    {
        Game g(Thor, Panther);
        g.active = g.actor = 0;
        g.phase = Attack;
        g.armor(1);
        g.pile[1].hand = {31};
        g.independent(1, 6);
        g.resume();
        play(g, -7, 2);
        assert(g.p[1].hp == 50 && g.pile[1].hand.empty() && !g.countStatus(1, suit));
    }
    {
        Game g(Thor, Panther);
        g.active = g.actor = 0;
        g.pile[0].hand = {7};
        g.pile[1].hand = {};
        g.armor(1);
        g.hammer(0);
        g.resume();
        play(g, -7, 1);
        assert(g.actor == 0 && g.countStatus(1, suit));
        play(g, -7, 1);
        assert(g.p[1].hp == 49 && !g.countStatus(1, suit) && g.pile[0].hand.empty());
    }
    for (int h : {Miles, Doctor, Witch}) {
        Game g(h, Loki);
        g.active = 0;
        g.faces = {1, 2, 3, 4, 5};
        auto ms = g.matches();
        assert(count_if(ms.begin(), ms.end(), [](const auto &m) { return m[0] == "slot3"; }) == 2);
    }
    {
        Game g(Widow, Thor);
        g.active = g.actor = 0;
        g.pile[0].upgrades = {26};
        g.pile[0].hand.clear();
        g.install(0, 20, false);
        assert(g.pile[0].hand.size() == 1);
    }
    {
        Game g(Witch, Doctor);
        g.active = g.actor = 0;
        g.add(0, "blast", 2);
        g.ultimate = true;
        g.startAttack(12, Kind::Ultimate);
        play(g, -6);
        assert(g.exchange.incoming[1].total() == 13 && g.actor == 0);
    }
    cout << "priority, maintenance and cross-hero checks passed" << endl;
}
