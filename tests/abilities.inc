// 每种技能模式都经过真实宣告、双方响应、停骰和选择，直到伤害结算完毕。
static void exerciseAbilities() {
    int pools = 0, cases = 0;
    for (int h = 0; h < 8; ++h) {
        int last = h == Doctor ? 1 : h == Thor ? 3 : 2;
        for (int level = 1; level <= last; ++level) {
            Game probe(h, Panther);
            probe.active = probe.actor = probe.roller = 0;
            probe.phase = Roll;
            auto &up = probe.pile[0].upgrades;
            if (level > 1) {
                for (int k = 0; k < 8; ++k) {
                    int id = upgradeId(h, k);
                    if (id >= 0)
                        up.insert(id);
                }
                if (level == 3) {
                    up.erase(19);
                    up.insert(20);
                }
            }
            map<Strings, Cards> samples;
            probe.faces.resize(5);
            function<void(int, int)> visit = [&](int pos, int low) {
                if (pos == 5) {
                    ++pools;
                    set<Strings> unique;
                    for (auto &key : probe.matches()) {
                        assert(unique.insert(key).second);
                        samples.emplace(key, probe.faces);
                    }
                    return;
                }
                for (int f = low; f <= 6; ++f) {
                    probe.faces[pos] = f;
                    visit(pos + 1, f);
                }
            };
            visit(0, 1);
            if (h != Panther) {
                for (int slot : {0, 1, 2, 3, 4, 5, 6, 8}) {
                    if (slot == 6 && (h == Widow || h == Doctor))
                        continue;
                    if (slot == 4 && h == Miles)
                        continue;
                    assert(any_of(samples.begin(), samples.end(),
                                  [&](auto &item) { return item.first[0] == "slot" + to_string(slot); }));
                }
            }
            for (auto &[key, pool] : samples) {
                Game g(h, Panther);
                g.active = g.actor = g.roller = 0;
                g.phase = Roll;
                g.pile[1].hand.clear();
                g.faces = pool;
                g.pile[0].upgrades = up;
                auto matches = g.matches();
                int ix = find(matches.begin(), matches.end(), key) - matches.begin();
                assert(g.act(0, option(g, -2, ix)) && g.phase == Declare);
                for (int step = 0; step < 120 && (g.phase != After || !g.pending.empty() || g.spinning || g.rollDone ||
                                                  !g.bursts.empty());
                     ++step) {
                    bool stopping = g.spinning && g.rollDone;
                    if (g.rollDone && !g.spinning) checkEffectWindow(g);
                    int k = autoMove(g);
                    assert(g.act(g.actor, k));
                    if (stopping) assert(g.rollDone && !g.spinning && g.actor == g.roller);
                }
                if (g.phase != After || g.actor != 0) {
                    cerr << "ability " << folder[h] << ' ' << key[0] << "/" << key[1] << " phase " << g.phase
                         << " actor " << g.actor << endl;
                    exit(1);
                }
                assert(g.pending.empty() && !g.spinning && g.bursts.empty() && g.continuations.empty());
                ++cases;
            }
        }
    }
    cout << pools << " dice pools, " << cases << " ability paths passed" << endl;
}
static void checkInterrupts() {
    // 效果骰可连续调整两颗，6 不得变 1，确认后恢复原进攻骰和行动方。
    Game witch(Witch, Loki);
    witch.active = witch.actor = witch.roller = 0;
    witch.faces = {1, 2, 3, 5, 6};
    witch.add(0, "prob", 2);
    Cards result;
    witch.rollFor(0, 3, [&](Cards v) { result = v; });
    witch.spinning = 0;
    witch.faces = {6, 4, 3};
    witch.pile[0].hand.clear();
    assert(witch.view(1)["moves"].empty() && witch.moves().size() == 4);
    assert(witch.act(0, option(witch, -6, 0)) && witch.act(0, option(witch, -6, 1)));
    confirmEffect(witch);
    assert(result == Cards({5, 5, 3}) && !witch.rollDone && witch.faces == Cards({1, 2, 3, 5, 6}));
    assert(!witch.countStatus(0, "prob"));
    for (int tier : {1, 2}) {
        Game curse(Witch, Panther);
        curse.active = curse.actor = 0;
        if (tier == 2)
            curse.pile[0].upgrades.insert(20);
        curse.curseRoll(0, 2, 0);
        curse.spinning = 0;
        curse.faces = {6, 6};
        curse.completeRoll();
        assert(int(curse.faces.size()) == tier && curse.spinning);
    }
    // 宇宙光耀在收入前可用敏捷防护。两端只有承担伤害的一方能选。
    Game cm(Captain, Widow);
    cm.active = cm.actor = 0;
    cm.pile[1].hand.clear();
    cm.pile[0].hand.clear();
    cm.add(0, "flare", 3);
    cm.add(1, "agile");
    cm.maintain(0);
    cm.resume();
    assert(cm.actor == 1 && cm.view(0)["moves"].empty() && cm.pile[0].hand.empty());
    assert(cm.act(1, option(cm, -7, 1)) && cm.spinning);
    assert(cm.act(1, 0));
    confirmEffect(cm);
    assert(cm.actor == 0 && cm.pile[0].hand.size() == 1 && !cm.protecting);
    assert(cm.p[1].hp == (cm.effectDice[0] <= 3 ? 49 : 47));
    // 两颗炸弹依次结算，不能跳过其一。
    Game bomb(Widow, Panther);
    bomb.active = bomb.actor = 0;
    bomb.pile[0].hand.clear();
    bomb.pile[1].hand.clear();
    bomb.armor(1);
    bomb.add(1, "bomb1", 2);
    bomb.tickBombs(1);
    bomb.resume();
    assert(bomb.act(1, option(bomb, -7, 1)));
    assert(bomb.p[1].hp == 45 && bomb.sideHits.empty() && bomb.pending.empty());
    // 动能爆发的防护和普通攻击使用不同的伤害池。
    Game burst(Panther, Widow);
    burst.active = burst.actor = 0;
    burst.pile[0].hand.clear();
    burst.startAttack(6);
    burst.add(1, "agile");
    burst.gain(0, 8);
    burst.pile[0].hand.clear();
    assert(burst.act(0, option(burst, 0)) && burst.actor == 1);
    assert(burst.act(1, option(burst, -6)) && burst.spinning && burst.act(1, 0));
    confirmEffect(burst);
    assert(burst.act(burst.actor, option(burst, 0)) && burst.act(burst.actor, option(burst, 0)));
    assert(burst.p[1].hp == 45 || burst.p[1].hp == 48);
    assert(burst.exchange.incoming[1].total() == 6 && burst.bursts.empty() && burst.burstTotal() == 5);
}
