// A failing match can be replayed with Check.exe flow 1 <seed>.
// Keep the policy random stream independent of the actual deck, dice and illusions.
static int stressFlow(int rounds, int start) {
    long long steps = 0, decisions = 0, interruptions = 0;
    for (int seed = start; seed < start + rounds * 64; ++seed) {
        int a = (seed / 8) % 8, b = seed % 8;
        Game g(a, b, seed);
        mt19937 policy(seed + 37);
        deque<string> trace;
        auto fail = [&](string why) {
            cerr << "flow " << seed << " " << heroName[a] << "/" << heroName[b] << " " << why
                 << " T" << g.turn << " phase " << g.phase << " passes " << g.passes << " actor " << g.actor
                 << " active " << g.active << " roller " << g.roller << " spin " << g.spinning << " rolls " << g.rolls
                 << "/" << g.defRolls << " pending " << g.pending.size() << " bursts " << g.bursts.size()
                 << " replies " << g.replies.size() << " rollingCard " << g.rollingCard << " extra " << g.extraCard
                 << " faces " << json(g.faces).dump() << endl;
            for (auto &line : trace) cerr << line << endl;
            return 1;
        };
        try {
            for (int k = 0; k < 3500 && g.phase != Over; ++k) {
                ++steps;
                auto moves = g.moves();
                if (moves.empty()) return fail("no moves");
                if (g.spinning) {
                    if (g.actor != g.roller || moves.size() != 1 || moves[0].group != -5)
                        return fail("spin owner");
                } else if (g.rollDone) {
                    if (!g.extraCard && (moves.back().group != 0 || g.actor != (g.roller ^ g.passes)))
                        return fail("effect roll priority");
                } else if (!g.pending.empty()) {
                    ++decisions;
                    if (g.actor != g.pending.front().who || moves.size() != g.pending.front().options.size())
                        return fail("choice owner");
                } else if (g.inReply()) {
                    ++interruptions;
                    const auto &reply = g.replies.back();
                    if (g.actor != reply.seat || moves.back().group != 0)
                        return fail("reply owner");
                    if (reply.turn != g.turn || reply.phase != g.phase)
                        return fail("stale reply");
                }
                if (!g.spinning && g.pending.empty() && !g.inReply() && !g.extraCard && !g.maintaining &&
                    g.phase != Declare && g.phase != Over &&
                    g.actor != (g.phaseOwner() ^ (g.passes == 1))) return fail("unexpected priority");
                if (g.act(1 - g.actor, 0)) return fail("inactive seat accepted");
                if (k % 89 == 0) {
                    auto own = g.view(g.actor), other = g.view(1 - g.actor);
                    if (!other.at("moves").empty() || other.contains("cardBlocks") ||
                        own.at("moves").size() != moves.size()) return fail("private options");
                    for (auto key : {"players", "phase", "actor", "turn", "dice", "history", "log", "spin",
                                     "question", "reply", "result", "effectRolling", "effectName", "effectReroll"})
                        if (own.at(key) != other.at(key)) return fail(string("snapshot mismatch ") + key);
                }
                // Mix ordinary play with unusual legal plays, including last-die rerolls, nested interrupts,
                // multiple responses to one action and the less popular branches of choice dialogs.
                vector<int> primary, effects, cards;
                for (int i = 0; i < int(moves.size()); ++i) {
                    auto &m = moves[i];
                    if (m.group == -2) primary.push_back(i);
                    if (m.group == -6 || m.group == -3) effects.push_back(i);
                    if (m.group > 0 && m.x != -1) cards.push_back(i);
                }
                auto pick = [&](auto &v) { return v[policy() % v.size()]; };
                int idx = policy() % moves.size();
                if (!effects.empty() && policy() % 3) idx = pick(effects);
                else if (!cards.empty() && policy() % 2) idx = pick(cards);
                else if (!primary.empty() && policy() % 3) idx = pick(primary);
                else if (policy() % 2) idx = autoMove(g);
                auto &m = moves.at(idx);
                int mask = m.group == -1 && !g.faces.empty() ? policy() % ((1 << g.faces.size()) - 1) : 0;
                if (trace.size() == 18) trace.pop_front();
                trace.push_back(to_string(g.phase) + "/" + to_string(g.actor) + " " + to_string(m.group) + " " +
                                (g.pending.empty() ? "" : g.pending.front().title + " ") + m.text);
                int turn = g.turn, active = g.active;
                // A new upkeep can immediately trigger another draw (e.g. Kinetic Energy).
                bool overLimit = g.pile[active].hand.size() > 6;
                if (!g.act(g.actor, idx, mask)) return fail("legal move refused");
                if (g.turn != turn && (g.turn != turn + 1 || g.active == active || overLimit))
                    return fail("invalid handoff");
                for (int i : {0, 1}) {
                    if (g.p[i].cp < 0 || g.p[i].cp > 15 || g.p[i].hp < 0 || g.p[i].hp > g.p[i].max_hp)
                        return fail("resources");
                    if (g.countStatus(i,"seal") != int(g.seals[i].size()) ||
                        g.countStatus(i,"trick") != int(g.trickOwners[i].size()) ||
                        g.countStatus(i,"beam") != int(g.beamTurns[i].size())) return fail("token metadata");
                    if (g.countStatus(i,"bomb1") + g.countStatus(i,"bomb2") > 2) return fail("bomb limit");
                    if (!g.pending.empty() || !g.continuations.empty() || g.spinning || g.phase == Over) continue;
                    auto &p = g.pile[i];
                    int total = g.heroes[i] == Panther ? 33 : 18 + int(kits[g.heroes[i]].cards.size());
                    int counts[64]{};
                    for (auto v : {&p.deck, &p.hand, &p.discarded, &g.book[i], &g.resolvingCards[i]})
                        for (int id : *v) ++counts[id];
                    for (int id : p.upgrades) ++counts[id];
                    if (g.rollingCard && i == g.roller) ++counts[g.rollingCard];
                    for (int id = 1; id <= total; ++id)
                        if (counts[id] != 1) return fail("card conservation " + to_string(i) + "/" + to_string(id));
                }
            }
            if (g.phase != Over || g.result.empty() || !g.moves().empty() || (g.p[0].hp && g.p[1].hp))
                return fail("end state");
        } catch (const exception &ex) { return fail(ex.what()); }
    }
    cout << rounds * 64 << " matches, " << steps << " actions, " << decisions << " choices, "
         << interruptions << " reply steps passed" << endl;
    return 0;
}
