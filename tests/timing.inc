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
    for (int a : {0, 1}) {
        // 投掷牌结算不受瞬时行动打断。把同一颗骰子改两次时，第二次按新值算。
        int b = 1 - a;
        Game g(Loki, Doctor);
        g.active = g.actor = g.roller = a;
        g.stage(Roll, a);
        g.faces = {5, 2, 3, 4, 5};
        g.rolls = 1;
        g.pile[a].hand = {18, 8};
        g.pile[b].hand = {8, 13};
        g.p[a].cp = g.p[b].cp = 3;
        play(g, 18, 0);
        assert(!g.inReply() && g.faces[0] == 6 && g.actor == a);
        assert(g.pile[a].hand == Cards{8} && g.p[a].cp == 2);
        g.stage(Declare, b);
        play(g, 13, 0);
        assert(!g.inReply() && g.faces[0] == 1 && g.actor == a && g.changed);
        assert(g.pile[b].hand == Cards{8} && g.p[b].cp == 1);
        play(g, 8, 0);
        assert(g.faces[0] == 2 && g.p[a].cp == 1 && !g.inReply());
        assert(g.moves().back().text == "确认改骰");
        play(g, 0);
        assert(g.actor == b && g.moves().back().text == "结束响应");
        play(g, 0);
        assert(g.phase == Roll && g.actor == a && g.rolls == 1);
        g.played = 8;
        g.effectDice = {3};
        auto before = g.view(a);
        assert(!g.act(a, option(g,-1), 31) && before == g.view(a));
    }
    {
        // 弃牌只能卖到六张。主要阶段仍允许主动出售，CP 满时提示不再增加。
        Game g(Captain, Panther);
        g.active = 0;
        g.stage(Discard, 0);
        g.p[0].cp = g.p[0].cp_max;
        g.pile[0].hand = {1, 2, 3, 4, 19, 20, 21};
        assert(option(g,0) < 0 && option(g,19,-1) >= 0);
        play(g, 1, -1);
        assert(g.p[0].cp == 15 && option(g,0) >= 0 && option(g,2,-1) < 0 && option(g,19,-1) < 0);
        g.stage(Main, 0);
        assert(option(g,2,-1) >= 0 && option(g,19,-1) >= 0);
        g.finalise();
        assert(g.log.front().find("CP 已满") != string::npos);
        g.add(0, "light", 1);
        g.add(0, "light", 2);
        assert(g.log.front().find("×1") != string::npos);
        auto previous = g.eventNumber;
        g.add(0, "light", 2);
        assert(g.eventNumber == previous);
    }
    // 响应牌的效果骰、幻象及主动飞锤都应重开确认，不能恢复用牌前的第一次确认。
    for (int a : {0, 1}) {
        int b = 1 - a;
        for (int h : {Witch, Loki, Thor}) {
            Game g(a ? h : Doctor, a ? Doctor : h, 17);
            g.active = a;
            g.roller = b;
            g.faces = {1, 3, 6};
            g.stage(h == Thor ? Main : Final, a);
            g.pile[a].hand.clear();
            g.pile[b].hand.clear();
            if (h == Thor)
                g.pile[b].hand = {1};
            else {
                g.exchange.incoming[b] = {8, Kind::Normal, true};
                if (h == Witch) g.pile[b].hand = {29};
                if (h == Loki) g.add(b, "illusion");
            }
            play(g, 0);
            assert(g.actor == b && g.passes == 1);
            if (h == Witch) {
                play(g, 29);
                assert(g.spinning && g.actor == b);
                play(g, -5);
                confirmEffect(g);
                assert(g.faces == Cards({1,3,6}) && g.roller == b);
            } else if (h == Loki) {
                play(g, -6);
                play(g, -7, 0);
                play(g, -7, 0);
                assert(g.actor == a);
                play(g, -7, 0);
                play(g, -7, 0);
            } else {
                play(g, -6);
                assert(g.p[a].hp == 49);
            }
            assert(g.actor == a && !g.passes && g.pending.empty());
            auto phase = g.phase;
            play(g, 0);
            assert(g.actor == b && g.passes == 1 && g.phase == phase);
            play(g, 0);
            assert(g.phase == (h == Thor ? Roll : After));
        }
    }
    // 即视感重开进攻时，已经不存在的骰子不能成为目标。与骰子无关的瞬时牌仍然结算一次。
    for (int a : {0, 1}) {
        for (int id : {9, 8}) {
            int b = 1 - a;
            Game g(a ? Loki : Doctor, a ? Doctor : Loki);
            g.active = g.roller = a;
            g.stage(Declare, b);
            g.faces = {2, 2, 3, 4, 5};
            g.rolls = 0;
            g.add(a, "again");
            g.pile[a].hand.clear();
            g.pile[b].hand = {id};
            g.p[b].cp = 4;
            play(g, id, 0);
            assert(g.inReply() && g.actor == a);
            play(g, -6);
            assert(g.phase == Roll && g.actor == a && g.faces.empty() && g.rolls == 3);
            if (id == 9) {
                assert(g.inReply());
                play(g, 0);
                assert(g.p[b].cp == 6 && g.pile[b].hand.empty());
            } else {
                assert(!g.inReply() && g.p[b].cp == 4 && g.pile[b].hand == Cards{8});
                assert(g.view(a)["reply"] == "" && !g.view(b).contains("replyCard"));
            }
            assert(!g.inReply() && !g.passes && g.actor == a && option(g, -1) >= 0);
        }
    }
    // 深红系带只在持有者自己的投掷阶段生效，持续到伤害结算结束。防御中新增封印延至下回合。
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
        assert(g.phase == Defense && !g.canPlay(0) && g.canPlay(1));
        g.faces = {1};
        g.advance();
        assert(g.phase == Final && !g.canPlay(0));
        while (!g.pending.empty())
            play(g, -7, 0);
        assert(!g.seals[0].empty());
        g.resolve();
        assert(g.canPlay(0) && g.canPlay(1) && !g.seals[0].empty());
        assert(!g.countStatus(0, "bands") && g.countStatus(1, "bands"));
        g.active = g.actor = 1;
        g.enterRoll();
        assert(g.canPlay(0) && !g.canPlay(1));
        g.advance();
        assert(g.canPlay(1) && !g.countStatus(1, "bands"));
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
