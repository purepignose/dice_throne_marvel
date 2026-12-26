static void testHeroFix() {
    for (int a : {0, 1}) {
        Game g(a ? Thor : Panther, a ? Panther : Thor);
        g.active = a;
        g.stage(Main, a);
        g.pile[a].hand = {28};
        g.pile[1 - a].hand.clear();
        g.p[a].cp = 0;
        assert(option(g, 28, 0) < 0 && option(g, 28, -1) >= 0);
        g.p[a].cp = 1;
        assert(g.act(a, option(g, 28, 0)) && g.p[a].cp == 0 && g.rollingCard == 28);
    }
    // 白板四伤害。先花费爆裂再计数，每次上限三点，每回合至多两次。
    for (int opponent : {Thor, Captain, Loki, Panther, Doctor, Miles, Widow}) {
        Game g(Witch, opponent);
        g.active = g.actor = 0;
        g.pile[1].hand.clear();
        g.faces = {1, 2, 3, 5, 6};
        g.skill = "slot0";
        g.sub = 3;
        g.add(0, "blast", 3);
        g.add(0, "prob", 1);
        g.witchSkill();
        auto &hit = g.exchange.incoming[1];
        assert(hit.amount == 4);
        assert(g.act(0, option(g, -6)) && hit.amount == 7);
        assert(g.act(0, option(g, -6)) && hit.amount == 9);
        assert(option(g, -6) < 0 && g.countStatus(0, "blast") == 1);
    }
    // 寡妇之怒可以取零至两张。五张升级加伤，六张升级从 01 开始倒计时。
    for (int take : {-1, 0, 1, 2}) {
        Game g(Widow, Panther);
        g.active = g.actor = 0;
        g.phase = Declare;
        g.skill = "slot8";
        g.pile[0].upgrades = {19, 20, 21, 22};
        g.pile[0].deck = take < 0 ? Cards{1} : Cards{1, 23, 24};
        g.widowSkill();
        for (int n = 0; n < take; ++n) {
            assert(!g.exchange.incoming[1].amount && !g.countStatus(1, "bomb2"));
            assert(g.act(0, option(g, -7, 0)));
        }
        if (take == 0 || take == 1)
            assert(g.act(0, option(g, -7, 2 - take)));
        assert(g.phase == Attack && g.pending.empty() && g.ultimate);
        assert(int(g.pile[0].upgrades.size()) == 4 + max(0, take));
        assert(g.exchange.incoming[1].kind == Kind::Ultimate);
        assert(g.exchange.incoming[1].total() == 10 + (take > 0));
        assert(g.countStatus(1, "bomb1") == (take == 2));
        assert(g.countStatus(1, "bomb2") == (take != 2));
    }
    for (int slot : {1, 5}) {
        Game g(Widow, Panther);
        g.active = 0;
        g.skill = "slot" + to_string(slot);
        g.pile[0].upgrades = {19, 20, 22, 23};
        g.widowSkill();
        assert(g.exchange.incoming[1].total() == 10);
        g.pile[0].upgrades.insert(slot == 1 ? 21 : 24);
        g.widowSkill();
        assert(g.exchange.incoming[1].total() == 13);
    }
    {
        Game g(Widow, Panther);
        g.active = 0;
        g.pile[0].upgrades = {21};
        auto hiddenMission = [&] {
            for (const auto &m : g.matches())
                if (m[0] == "slot1" && m[1] == "1")
                    return true;
            return false;
        };
        g.faces = {1, 2, 3, 6, 6};
        assert(!hiddenMission());
        g.faces = {1, 2, 3, 4, 6};
        assert(hiddenMission());
    }
    for (int face : {1, 6}) {
        Game g(Panther, Widow);
        g.active = 0;
        g.pile[0].hand.clear();
        g.stage(Final, 1);
        g.pile[1].hand = {31};
        auto &hit = g.exchange.incoming[1];
        hit = {7, Kind::Normal, false};
        assert(option(g, 31) == -1);
        hit.attack = true;
        int cp = g.p[1].cp;
        assert(g.act(1, option(g, 31)) && g.rollDone);
        auto done = std::move(g.rollDone);
        g.spinning = 0;
        done({face, face});
        assert(g.p[1].cp == cp + (face == 1));
        assert(hit.total() == (face == 6 ? 3 : 7));
    }
    // 注入固定的效果骰，验证成功、失败、后续增伤与独立伤害。
    for (int face : {3, 4, 5, 6}) {
        Game g(Panther, Thor);
        g.active = 0;
        g.pile[0].hand.clear();
        g.stage(Final, 1);
        g.p[1].hp = 4;
        g.pile[1].hand = {30};
        auto &hit = g.exchange.incoming[1];
        hit = {10, Kind::Normal, true};
        hit.halves = 1;
        g.p[1].cp = 1;
        assert(option(g, 30) < 0);
        g.p[1].cp = 2;
        assert(g.act(1, option(g, 30)) && g.rollDone && g.p[1].cp == 0);
        auto done = std::move(g.rollDone);
        g.spinning = 0;
        done({face});
        bool saved = face == 4 || face == 5;
        assert(hit.total() == (saved ? 3 : 5));
        hit.modify(2);
        g.independent(1, 1);
        assert(hit.total() == (saved ? 2 : 6));
        g.resolve();
        assert(g.p[1].hp == int(saved));
        assert((g.phase == Over) == !saved);
    }
}
