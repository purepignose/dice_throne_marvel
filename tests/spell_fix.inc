static void testSpellFix() {
    // 全知之眼必须先放回所有未准备的牌，才能建立终极攻击和施法选项。
    for (int a : {0, 1}) {
        Game g(a ? Thor : Doctor, a ? Doctor : Thor);
        g.active = a;
        g.stage(Declare, a);
        g.pile[a].deck = {1, 2, 3, 4, 5};
        g.skill = "slot8";
        g.doctorSkill();
        auto &hit = g.exchange.incoming[1 - a];
        for (int i = 0; i < 5; ++i) {
            assert(g.phase == Declare && hit.amount == 0 && g.pending.size() == 1);
            assert(g.pending.front().title.find("重排牌顶") == 0);
            assert(g.act(a, option(g, -7, 0)));
        }
        assert(g.pile[a].deck == Cards({5, 4, 3, 2, 1}));
        assert(g.phase == Attack && hit.amount == 10 && hit.kind == Kind::Ultimate);
        assert(g.pending.size() == 1 && g.pending.front().title.find("维山帝之书") == 0);
        assert(g.act(a, option(g, -7, 0)) && hit.amount == 11 && g.pending.empty());
    }
    auto action = [](Game &g, const string &label) {
        int index = 0;
        for (const auto &move : g.moves()) {
            if (move.group == -6 && move.text == label)
                return index;
            ++index;
        }
        return -1;
    };
    auto play = [](Game &g, int group, int choice = -9) {
        int index = option(g, group, choice);
        assert(index >= 0 && g.act(g.actor, index));
    };
    // 终极魔法只枚举本局英雄提示卡上的正面状态，镜像局不重复。
    const map<int, set<string>> positives = {
        {Thor, {"驭电", "破防"}}, {Widow, {"敏捷"}}, {Doctor, {"预感", "即视感"}},    {Miles, {}},
        {Panther, {"动能"}},      {Witch, {}},       {Captain, {"宇宙光耀", "光辉"}}, {Loki, {"诡计多端"}}};
    for (const auto &[opponent, extra] : positives) {
        Game g(opponent, Witch);
        g.active = g.actor = 1;
        g.add(1, "magic");
        set<string> expected = {"爆裂", "终极魔法", "操控概率"};
        expected.insert(extra.begin(), extra.end());
        const string prefix = "终极魔法 · 获得";
        for (const auto &m : g.moves())
            if (m.group == -6 && m.text.find(prefix) == 0)
                assert(expected.erase(m.text.substr(prefix.size())) == 1);
        assert(expected.empty());
        if (opponent == Panther || opponent == Loki) {
            g.pile[0].hand.clear();
            assert(g.act(1, action(g, prefix + *extra.begin())));
            assert(g.pending.empty() && !g.countStatus(1, "magic"));
            if (opponent == Panther)
                assert(g.countStatus(1, energy) == 1);
            else
                assert(g.countStatus(1, "trick") == 1 && g.trickOwners[1].at(0) == 0);
        }
    }
    {
        Game g(Witch, Doctor);
        g.active = g.actor = 0;
        g.add(0, "magic");
        g.pile[1].hand = {24};
        assert(g.act(0, action(g, "终极魔法 · 获得即视感")));
        assert(g.actor == 1 && g.view(0)["moves"].empty());
        play(g, -7, 1);
        assert(g.actor == 0 && g.pile[1].hand.empty() && g.pile[1].discarded.back() == 24);
        assert(!g.countStatus(0, "again") && !g.countStatus(0, "magic"));
    }
    {
        Game g(Panther, Witch);
        g.active = g.actor = 0;
        g.pile[0].hand = {30};
        g.pile[1].hand = {29, 32};
        g.add(1, "prob", 2);
        g.startAttack(5);
        play(g, 30);
        play(g, -5);
        play(g, 0);
        // 坚定不移的奖励骰允许掌控混沌修改，不能提前打出魔法盾。
        assert(g.actor == 1 && g.rollingCard == 30 && option(g, 29) < 0);
        int old = g.faces[0];
        play(g, 32, 0);
        assert(g.faces[0] != old && !g.countStatus(1, "prob") && g.rollingCard == 30);
    }
    // 博萨特之雷触发黑豹爆发时，不能先施放第二张法术回血。
    for (int hp : {5, 6}) {
        Game g(Doctor, Panther);
        g.active = g.actor = 0;
        g.p[0].hp = hp;
        g.pile[1].hand.clear();
        g.gain(1, 7);
        g.startAttack(6);
        g.book[0] = {20};
        g.pile[0].discarded = {22, 24};
        g.cast(0, 20, false, [] {});
        play(g, -7, 0);
        assert(g.p[1].hp == 47 && !g.bursts.empty() && g.actor == 1 && option(g, -7) < 0);
        play(g, 0);
        play(g, 0);
        if (hp == 5) {
            assert(g.phase == Over && g.p[0].hp == 0 && g.moves().empty());
        } else {
            assert(g.phase == Attack && g.actor == 0 && g.p[0].hp == 1);
            play(g, -7, 0);
            play(g, -7, 0);
            assert(g.p[0].hp == 4 && g.pending.empty() && g.pile[0].discarded.size() == 3);
        }
    }
}
