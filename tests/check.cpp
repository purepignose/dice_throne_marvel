#include <cassert>
#undef assert
#define assert(test)                                                                                         \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            std::cerr << "FAILED " << __FILE__ << " line " << __LINE__ << ": " << #test << std::endl;                           \
            std::exit(1);                                                                                    \
        }                                                                                                    \
    } while (false)
using namespace std;
int option(Game &g, int group, int x = -9) {
    int k = 0;
    for (auto &m : g.moves()) {
        if (m.group == group && (x == -9 || m.x == x))
            return k;
        ++k;
    }
    return -1;
}
int autoMove(Game &g) {
    int k = option(g, -2);
    if (k < 0)
        k = option(g, -1);
    if (k < 0)
        k = option(g, -3);
    if (k < 0)
        k = option(g, 0);
    return k < 0 ? 0 : k;
}
void cardGuidanceChecks() {
    int checked = 0;
    for (int h = 0; h < 8; ++h) {
        Game g(h, Panther);
        g.active = g.actor = g.roller = 0;
        g.pile[0].hand.clear();
        g.p[0].cp = 9;
        g.faces = {2, 2, 2, 2, 2};
        int last = h == Panther ? 33 : 18 + int(kits[h].cards.size());
        for (int id = 1; id <= last; ++id) {
            auto guide = cardGuide(h, id);
            assert(!guide.timing.empty() && !guide.detail.empty());
            g.pile[0].hand.push_back(id);
            ++checked;
        }
        for (auto phase : {Main, Roll, Declare, Extra, Attack, Defense, Final, After, Discard}) {
            g.stage(phase, 0);
            auto j = g.view(0);
            assert(!g.view(1).contains("cardBlocks"));
            for (int id : g.pile[0].hand) {
                bool play = false;
                for (auto &m : j["moves"])
                    if (m[0] == id && m[2] != -1)
                        play = true;
                assert(play != j["cardBlocks"].contains(to_string(id)));
                if (!play)
                    assert(!str(j["cardBlocks"][to_string(id)]).empty());
            }
            if (phase == Roll)
                assert(str(j["cardBlocks"]["14"]).find("点数不同") != string::npos);
        }
        g.stage(Main, 0);
        if (h == Captain) {
            g.p[0].cp = 0;
            assert(g.view(0)["cardBlocks"]["27"] == "费用不足，还差 1 CP。");
        }
        if (h == Doctor) {
            g.flags[0]["prepared"] = 1;
            assert(str(g.view(0)["cardBlocks"]["19"]).find("已准备") != string::npos);
        }
        if (h == Thor) {
            g.pile[0].upgrades.insert(20);
            assert(str(g.view(0)["cardBlocks"]["19"]).find("更高等级") != string::npos);
        }
    }
    assert(checked == 265);
    cout << checked << " card guides and 9 phase checks passed" << endl;
}
void rules() {
    cardGuidanceChecks();
    {
        Game test(Thor, Loki);
        test.active = 0;
        test.p[1].hp = 7;
        auto &hit = test.exchange.incoming[1];
        hit = {15, Kind::Normal, true};
        hit.survivor = &test.p[1];
        test.resolve();
        assert(test.p[1].hp == 1 && test.history.front()[3]["absorbed"] == 9);
        test.p[0].cp = 3;
        test.p[1].setStatus("illusion", 0);
        test.actor = 1;
        test.p[1].cp = 3;
        assert(test.forecast({28, "", 2}) == json::array({{1, "cp", 3, 0}, {1, "illusion", 0, 2}}));
        test.actor = 0;
        test.p[0].setStatus(energy, 2);
        auto transfer = test.forecast({1, "", 0, 0});
        assert(transfer.back() == json::array({1, energy, 0, 1}));
        assert(test.p[0].getStatus(energy) == 2 && test.p[1].getStatus(energy) == 0);
    }
    for (int defender : {0, 1}) {
        Game t;
        int attacker = 1 - defender;
        t.active = t.roller = attacker;
        t.pile[attacker].hand.clear();
        t.pile[defender].hand = {13, 10};
        t.p[defender].cp = 3;
        t.faces = {1, 2, 3, 4, 5};
        t.stage(Roll, attacker);
        assert(t.act(attacker, option(t, -2)) && t.phase == Declare && t.actor == defender);
        assert(option(t, 10) < 0 && option(t, 13, 0) >= 0);
        assert(t.act(defender, option(t, 13, 0)));
        assert(t.changed && t.faces[0] != 1 && t.p[defender].cp == 1);
        t.stage(Defense, defender);
        t.exchange.incoming[defender] = {8, Kind::Normal, true};
        t.faces = {4, 4, 4};
        assert(option(t, 10) < 0);
        auto pass = [&] { assert(t.act(t.actor, option(t, 0))); };
        pass();
        pass();
        assert(t.phase == Final && t.actor == attacker);
        pass();
        assert(t.actor == defender && option(t, 10, defender) >= 0);
        auto before = t.view(defender);
        auto preview = before["moves"][option(t, 10, defender)][4]["forecast"];
        assert(preview == json::array({{defender, "cp", 1, 0}, {defender, "hit", 8, 2}}));
        assert(t.view(attacker)["moves"].empty());
        assert(t.act(defender, option(t, 10, defender)));
        assert(t.p[defender].cp == 0 && t.exchange.incoming[defender].total() == 2);
        pass();
        pass();
        assert(t.p[defender].hp == 48);
        assert(t.history.front()[3]["absorbed"] == 6 && t.history.front()[3]["after"] == 48);
        assert(t.history.front()[3]["detail"].get<string>().find("下次一定") != string::npos);
        t.exchange.incoming[defender] = {9, Kind::Normal, true, 1, 2};
        t.actor = defender;
        t.armor(defender);
        assert(t.forecast({-3, ""})[0] == json::array({defender, "hit", 3, 2}));
        assert(t.exchange.incoming[defender].blocked == 2 && t.p[defender].hasStatus(suit));
    }
    Game g;
    g.faces = {1, 4, 4, 4, 6};
    assert(g.matches().size() == 1 && g.matches()[0][0] == "heart_shaped_herb");
    g.faces = {1, 2, 3, 4, 5};
    assert(g.matches().size() == 3);
    g.active = g.actor = 0;
    g.gain(0, 7);
    g.gain(0, 1);
    assert(g.bursts.size() == 1 && g.p[0].cp == 4 && g.pile[0].hand.size() == 6);
    g.resolve();
    assert(g.p[1].hp == 45 && g.p[0].hp == 50 && !g.p[0].hasStatus(energy));
    g.armor(0);
    g.armor(0);
    assert(g.p[0].getStatus(suit) == 1);
    g.skill = "meteor_strike";
    g.sub = 2;
    g.selectskill();
    assert(g.exchange.incoming[1].amount == 9);
    g.p[0].hp = 2;
    g.p[1].hp = 3;
    g.exchange.incoming[0].amount = 2;
    g.resolve();
    assert(g.phase == Over && g.result == "双方平局");
    for (int id = 1; id <= 33; ++id) {
        Game t;
        t.actor = t.active = t.roller = 0;
        t.pile[1].hand.clear();
        t.pile[0].hand = {id};
        if (id != 32)
            t.armor(0);
        t.gain(0, 3);
        t.p[0].cp = 10;
        t.faces = {1, 2, 3, 4, 6};
        if (id >= 10 && id <= 18)
            t.phase = Roll;
        if (id == 8)
            t.phase = Roll;
        if (id == 16 || id == 17) {
            t.phase = Defense;
            t.roller = 1;
        }
        if (id == 10 || id == 31) {
            t.phase = Final;
            t.exchange.incoming[0].amount = 7;
        }
        if (id == 29 || id == 30)
            t.startAttack(6);
        auto choices = t.moves();
        int k = 0;
        while (k < int(choices.size()) && (choices[k].group != id || choices[k].x == -1))
            ++k;
        if (k >= int(choices.size()))
            cerr << "id " << id << endl;
        assert(k < int(choices.size()));
        assert(t.act(0, k));
        if (t.spinning)
            assert(t.act(t.actor, 0));
        if (t.extraCard)
            assert(t.act(0, 0));
        if (t.spinning)
            assert(t.act(t.actor, 0));
        assert(!t.extraCard);
        if (id >= 19 && id <= 26)
            assert(t.pile[0].has(id));
        if (id == 10 || id == 31)
            assert(t.exchange.incoming[0].total() == 1);
        if (id == 5 || id == 6)
            assert(t.pile[0].hand.size() == size_t(8 - id));
    }
    for (int run = 0; run < 100; ++run) {
        Game t;
        for (int n = 0; n < 1500 && t.phase != Over; n++) {
            auto m = t.moves();
            assert(!m.empty());
            int k = t.rng() % 2 ? autoMove(t) : int(t.rng() % m.size());
            assert(t.act(t.actor, k));
            for (int i = 0; i < 2; i++) {
                auto &h = t.pile[i];
                assert(h.deck.size() + h.hand.size() + h.discarded.size() + h.upgrades.size() +
                           (t.rollingCard && i == t.roller) ==
                       33);
                assert(t.p[i].cp >= 0 && t.p[i].cp <= 15);
            }
        }
        assert(t.phase == Over);
    }
    cout << "rules, all cards and 100 matches passed" << endl;
}
void network() {
    Link a, b;
    a.open();
    assert(a.waiting);
    b.join("127.0.0.1");
    assert(b.online);
    auto pump = [&]() {
        for (int i = 0; i < 500 && (a.rev != b.rev || !a.rev || b.pending); i++) {
            a.poll();
            b.poll();
            sf::sleep(sf::milliseconds(1));
        }
        assert(a.rev && a.rev == b.rev && !b.pending);
    };
    pump();
    assert(a.selecting() && b.selecting() && !a.game);
    for (int id = -1; id <= Link::rosterSize; ++id) {
        if (playable(id))
            continue;
        b.move(Link::Browse, id);
        pump();
        if (id >= 0 && id < Link::rosterSize)
            assert(a.cursor[1] == id);
        else
            assert(a.cursor[1] >= 0 && a.cursor[1] < Link::rosterSize);
        b.move(Link::Lock, id);
        pump();
        assert(!a.locked[1] && !a.game);
    }
    b.move(Link::Browse, 0);
    pump();
    b.move(Link::Lock, Link::panther);
    pump();
    assert(!a.locked[1] && a.cursor[1] == 0);
    b.move(Link::Browse, Link::panther);
    pump();
    a.move(Link::Lock, Link::panther);
    pump();
    assert(b.state["locked"][0] == true);
    a.move(Link::Unlock);
    pump();
    assert(!a.locked[0]);
    a.move(Link::Lock, Link::panther);
    b.move(Link::Lock, Link::panther);
    for (int k = 0; k < 500 && b.rev != a.rev; ++k) {
        b.poll();
        sf::sleep(sf::milliseconds(1));
    }
    assert(b.rev == a.rev && b.pending);
    pump();
    assert(a.game && !b.selecting());
    for (int i = 0; i < 1500; i++) {
        auto &g = *a.game;
        assert(b.state == g.view(1) && a.state == g.view(0));
        assert(b.state["hand"] == g.pile[1].hand && !b.state["players"][0].contains("hand"));
        assert(a.state["hand"] == g.pile[0].hand && !a.state["players"][1].contains("hand"));
        if (g.phase == Over) {
            int turns = g.turn;
            a.close();
            for (int k = 0; k < 100 && b.online; k++) {
                b.poll();
                sf::sleep(sf::milliseconds(2));
            }
            assert(!b.online && b.state["phase"] == Over);
            cout << "TCP passed, turns " << turns << endl;
            return;
        }
        assert(!g.act(1 - g.actor, 0));
        (g.actor ? b : a).move(autoMove(g));
        pump();
    }
    assert(false);
}
void render() {
    sf::RenderTexture rt;
    assert(rt.create(1440, 900));
    Link a;
    UI u(rt, a);
    auto capture = [&](string name) {
        u.frame();
        rt.display();
        assert(rt.getTexture().copyToImage().saveToFile(name + ".png"));
    };
    u.reduced = true;
    for (int k = 0; k < Link::rosterSize; ++k) {
        a.cursor = {k, Link::rosterSize - 1 - k};
        a.state = a.view(k % 2);
        u.frame();
        assert(u.shown[0] == k && u.shown[1] == Link::rosterSize - 1 - k);
    }
    assert(u.portraits.size() == Link::rosterSize);
    u.reduced = false;
    a.cursor = {Link::panther, 0};
    a.state = a.view(0);
    u.frame();
    u.pickedAt[0] = u.pickedAt[1] = -1;
    capture("marvel-select");
    a.cursor.fill(Link::panther);
    a.locked[1] = true;
    a.state = a.view(0);
    capture("selection");
    assert(u.shown[0] == Link::panther && u.ready[1]);
    a.state = a.view(1);
    u.frame();
    assert(u.ready[1] && !u.ready[0]);
    a.close();
    capture("lobby");
    assert(u.portraits.empty());
    u.clicked = true;
    u.mouse = {134, 740};
    u.frame();
    assert(u.info == 2);
    u.clicked = true;
    u.mouse = {1300, 53};
    u.frame();
    assert(u.info == 0);
    Game g;
    g.active = 0;
    g.actor = 0;
    g.faces = {1, 2, 3, 4, 5};
    g.rolls = 1;
    g.phase = Roll;
    g.pile[0].hand = {1, 3, 5, 8, 11, 21};
    g.armor(0);
    g.gain(0, 5);
    a.state = g.view(0);
    capture("board");
    for (bool ok : u.audio.loaded)
        assert(ok);
    assert(u.prompt().find("重投") != string::npos);
    g.pile[1].upgrades.insert(19);
    a.state = g.view(0);
    auto before = a.state;
    u.mouse = {210, 206};
    u.clicked = true;
    u.frame();
    assert(u.opponent && u.viewing() == 1 && u.upgraded(0) && !u.upgraded(0, true));
    assert(a.state == before && u.action == -1);
    u.reduced = true;
    capture("opponent");
    u.mouse = {65, 318};
    u.clicked = true;
    u.frame();
    assert(u.info == 10 && u.inspect == 0);
    capture("other-skill");
    u.info = 0;
    u.mouse = {195, 154};
    u.clicked = true;
    u.frame();
    assert(u.info == 2);
    u.info = 0;
    u.reduced = false;
    sf::Event tab{};
    tab.type = sf::Event::KeyPressed;
    tab.key.code = sf::Keyboard::Tab;
    u.key(tab);
    assert(!u.opponent && u.viewing() == 0);
    u.mouse = {645, 202};
    u.clicked = true;
    u.frame();
    assert(u.audio.muted);
    u.clicked = true;
    u.frame();
    assert(!u.audio.muted);
    Game defense;
    defense.active = 1;
    defense.actor = defense.roller = 0;
    defense.phase = Defense;
    defense.defRolls = 1;
    defense.exchange.incoming[0] = {7, Kind::Normal, true};
    a.state = defense.view(0);
    assert(u.prompt().find("投掷防御骰") != string::npos);
    capture("defending");
    a.state = defense.view(1);
    assert(u.prompt().find("等待对方") != string::npos);
    a.state = g.view(0);
    auto cue = a.state;
    cue["activated"] = true;
    u.audio.sync(a.state, cue);
    assert(u.audio.sounds[GameAudio::Skill].getStatus() == sf::Sound::Playing);
    cue["activated"] = false;
    cue["played"] = 3;
    u.audio.sync(a.state, cue);
    assert(u.audio.sounds[GameAudio::Card].getStatus() == sf::Sound::Playing);
    cue["played"] = 0;
    cue["players"][0]["hp"] = 43;
    u.audio.sync(a.state, cue);
    assert(u.audio.sounds[GameAudio::Hit].getStatus() == sf::Sound::Playing);
    cue["spin"] = 31;
    u.audio.sync(a.state, cue);
    assert(u.audio.sounds[GameAudio::Rolling].getStatus() == sf::Sound::Playing);
    auto settled = a.state;
    settled["stopped"] = 31;
    u.audio.sync(cue, settled);
    assert(u.audio.sounds[GameAudio::Rolling].getStatus() == sf::Sound::Stopped);
    assert(u.audio.sounds[GameAudio::Stop].getStatus() == sf::Sound::Playing);
    cout << "panel, phase and SFML audio checks passed" << endl;
    u.mouse = {950, 432};
    capture("skill-hover");
    assert(u.hovered == 0);
    u.mouse = {UI::handX(4, int(a.state["hand"].size())) + 58, 756};
    capture("hand-hover");
    assert(u.hoverCard == 11);
    u.mouse = {UI::handX(5, int(a.state["hand"].size())) + 58, 760};
    capture("compare");
    assert(u.hoverCard == 21);
    for (int k = 0; k < 9; k++) {
        auto r = areaFor(k, 18, 128, 834, 509);
        u.mouse = {r.left + r.width / 2, r.top + r.height / 2};
        u.clicked = true;
        u.frame();
        assert(u.info == 10 && u.inspect == k);
        u.reduced = true;
        capture("skill-" + to_string(k));
        u.info = 0;
        u.reduced = false;
    }
    g.pile[0].upgrades.insert(22);
    a.state = g.view(0);
    u.inspect = 3;
    u.info = 10;
    u.reduced = true;
    assert(u.upgraded(3));
    capture("upgrade");
    u.info = 0;
    u.reduced = false;
    g.pile[0].upgrades.clear();
    a.state = g.view(0);
    u.info = 1;
    u.clicked = true;
    u.mouse = {725, 800};
    u.frame();
    assert(u.info == 10 && u.inspect == 8);
    auto tap = [&](float x, float y) {
        u.mouse = {x, y};
        u.clicked = true;
        u.frame();
    };
    tap(500, 455);
    assert(u.info == 10);
    tap(44, 445);
    assert(u.info == 1);
    tap(4, 4);
    assert(!u.info);
    u.info = 8;
    tap(520, 600);
    assert(u.info == 8);
    tap(1244, 589);
    assert(!u.info && u.action == -1);
    u.info = 2;
    tap(310, 252);
    assert(u.zoom == 1);
    tap(16, 632);
    assert(!u.info && !u.zoom);
    u.leaving = true;
    tap(108, 111);
    assert(!u.leaving && !a.state.is_null());
    u.info = 4;
    u.selected = 21;
    tap(250, 290);
    assert(u.selected == 21);
    tap(1345, 710);
    assert(!u.selected && u.info == 4);
    tap(1345, 710);
    assert(!u.info);
    u.selected = 8;
    tap(939, 340);
    assert(u.chosenDie == 2);
    tap(1215, 593);
    assert(!u.selected && u.action < 0 && u.chosenDie == -1);
    u.selected = 8;
    u.mouse = {1110, 361};
    u.clicked = true;
    capture("card");
    assert(u.chosenDie == 3);
    u.clicked = true;
    u.mouse = {710, 598};
    u.frame();
    assert(u.action == -1 && u.preview >= 0 && g.faces[3] == 4 && g.p[0].cp == 2);
    capture("card");
    u.clicked = true;
    u.mouse = {1110, 757};
    u.frame();
    assert(u.action >= 0 && g.moves()[u.action].x == 3 && g.moves()[u.action].y == 3);
    assert(g.act(0, u.action));
    assert(g.faces[3] == 3 && g.p[0].cp == 1);
    g.p[0].cp = 5;
    assert(g.act(0, option(g, 11, 0)));
    assert(g.extraCard == 11);
    a.state = g.view(0);
    ++a.rev;
    u.frame();
    assert(u.selected == 11);
    tap(10, 512);
    assert(u.selected == 0 && u.action == -1);
    tap(1220, 588);
    assert(u.selected == 11 && u.action == -1);
    tap(11, 715);
    assert(!u.selected);
    assert(option(g, 11, 0) == -1);
    assert(g.act(0, option(g, 11, 1)));
    assert(g.extraCard == 0);
    g.pile[0].hand = {12};
    assert(g.act(0, option(g, 12, 0)));
    assert(g.spinning == 1 && g.act(0, 0));
    assert(g.act(0, option(g, 12, 0)));
    assert(g.spinning == 1 && g.act(0, 0));
    assert(!g.extraCard);
    assert(g.p[0].cp == 1);
    g.faces = {1, 2, 3, 4, 5};
    g.rolls = 2;
    g.pile[0].hand = {1, 3, 5, 8, 11, 21};
    assert(g.act(0, option(g, -1), 2));
    assert(g.spinning == 29 && g.faces[1] == 2);
    assert(g.view(1)["spin"] == 29);
    a.state = g.view(0);
    ++a.rev;
    u.tick(10);
    auto snap = [&](string name, float time) {
        u.tick(time);
        rt.display();
        assert(rt.getTexture().copyToImage().saveToFile(name + ".png"));
    };
    u.mouse = {958, 600};
    u.clicked = true;
    snap("reels", 10.24f);
    assert(u.action == 0);
    sf::Event spaceKey{};
    spaceKey.type = sf::Event::KeyPressed;
    spaceKey.key.code = sf::Keyboard::Space;
    u.key(spaceKey);
    u.tick(11);
    assert(u.action == 0);
    assert(u.running == 29 && g.moves().size() == 1);
    assert(g.faces == Cards({0, 2, 0, 0, 0}));
    assert(!g.act(1, 0) && !g.act(0, 1));
    assert(g.act(0, 0) && g.spinning == 0 && g.stopped == 29);
    assert(g.faces[1] == 2 && g.rolls == 1);
    a.state = g.view(0);
    ++a.rev;
    u.tick(11.01f);
    u.tick(11.3f);
    assert(a.state["players"][1]["tray"].empty());
    assert(a.state["players"][0]["tray"].size() == 2);
    u.mouse = {352, 60};
    u.clicked = true;
    u.tick(11.4f);
    assert(u.info == 8);
    snap("tray", 11.5f);
    for (int i = 0; i < 6; i++)
        g.p[0].setStatus("future_" + to_string(i), i + 1);
    a.state = g.view(0);
    ++a.rev;
    u.info = 0;
    u.tick(12);
    assert(a.state["players"][0]["tray"].size() == 8);
    u.info = 8;
    u.scroll = 25;
    u.tick(12.5f);
    assert(u.scroll == 4);
    u.info = 0;
    u.mouse = {200, 160};
    u.clicked = true;
    u.tick(13);
    assert(u.info == 2);
    snap("guide", 13.1f);
    u.mouse = {410, 392};
    u.clicked = true;
    u.tick(13.2f);
    assert(u.zoom == 1);
    u.cardScroll = 1278;
    snap("reading", 14);
    u.zoom = 2;
    u.tick(14.2f);
    u.info = 0;
    u.zoom = 0;
    g.p[0].statuses.clear();
    g.gain(0, 8);
    g.p[1].loseHP(8);
    g.spinning = 0;
    a.state = g.view(0);
    ++a.rev;
    u.tick(15);
    snap("burst", 15.24f);
    // Empty trays have no interactive placeholder. An upgraded defence can
    // throw and recall between two frames with no net change of ownership.
    for (int me : {0,1}) {
        Game match(Thor, Panther);
        match.active = 1;
        match.actor = match.roller = 0;
        match.pile[1].hand.clear();
        match.pile[0].upgrades.insert(upgradeId(Thor,7));
        match.faces = {1,1,2,3};
        Link local;
        UI board(rt,local);
        local.state=match.view(me);
        ++local.rev;
        board.mouse={me==1 ? 320.f : 1034.f,68.f};
        board.clicked=true;
        board.tick(1);
        assert(!board.info && board.tooltip.empty() && board.hotStatus.empty());
        match.thorDefense(0);
        match.resume();
        assert(match.hammerMoves[0]==2 && !match.away[0]);
        local.state=match.view(me);
        ++local.rev;
        board.tick(2);
        assert(board.hammers.size()==2 && !board.hammers[0].recall && board.hammers[1].recall);
        assert((board.hammers[0].from<board.hammers[0].to)==(me==0));
        board.tick(2.25f);
        board.tick(2.75f);
        board.tick(4);
        assert(board.hammers.empty());
    }
    for(int seat:{0,1}) {
        Game game(Miles,Miles);
        game.active=1-seat;
        game.beginDefense(seat);
        Link link;
        link.state=game.view(seat);
        assert(game.view(1-seat)["moves"].empty());
        UI board(rt,link);
        auto &options=link.state["moves"];
        assert(options.size()==2 && options[0][4]["skill"]=="slot4" && options[1][4]["skill"]=="slot7");
        for(int k:{0,1}) {
            assert(options[k][4]["seat"]==seat);
            board.mouse={400.f+466*k,260};
            board.tick(1+k);
            assert(board.info==11 && board.action<0);
        }
        assert(game.act(seat,1) && game.defenseMode==1);
    }
    cout << "render passed" << endl;
}
// 以两个独立进程验证网络，不共享 Game 或随机数。
#include "accept.inc"
#include "effect_rolls.inc"
int separate(bool host, int choice) {
    Link l;
    if (host)
        l.open();
    else
        l.join("127.0.0.1");
    for (int i = 0; i < 15000; ++i) {
        l.poll();
        if (!l.error.empty()) {
            cerr << l.error;
            return 2;
        }
        if (!l.state.is_null() && !l.pending) {
            auto &j = l.state;
            if (l.selecting()) {
                int me = j["me"];
                if (j["cursor"][me] != choice)
                    l.move(Link::Browse, choice);
                else if (!j["locked"][me].get<bool>())
                    l.move(Link::Lock, choice);
                sf::sleep(sf::milliseconds(2));
                continue;
            }
            if (j["phase"] == Over) {
                cout << j["turn"] << " " << j["result"] << " " << j["players"][0]["hp"] << " "
                     << j["players"][1]["hp"] << endl;
                sf::sleep(sf::milliseconds(120));
                return 0;
            }
            if (j["actor"] == j["me"]) {
                int best = 0, rank = 0;
                for (size_t k = 0; k < j["moves"].size(); ++k) {
                    int group = j["moves"][k][0];
                    int score = group == -2 ? 4 : group == -1 ? 3 : group == -3 ? 2 : group == 0 ? 1 : 0;
                    if (score > rank) {
                        best = int(k);
                        rank = score;
                    }
                }
                l.move(best);
            }
        }
        sf::sleep(sf::milliseconds(2));
    }
    return 3;
}
#include "seats.inc"
#include "flow.inc"
int main(int argc, char **argv) {
    if (argc > 1 && string(argv[1]) == "flow")
        return stressFlow(argc > 2 ? stoi(argv[2]) : 10, argc > 3 ? stoi(argv[3]) : 0);
    if (argc == 6 && string(argv[1]) == "pair")
        return seatSeries(stoi(argv[2]), stoi(argv[3]), stoi(argv[4]), stoi(argv[5]));
    if(argc==3 && string(argv[1])=="seats") return seatSeries(stoi(argv[2]));
    if (argc > 1 && string(argv[1]) == "host")
        return separate(true, argc > 2 ? stoi(argv[2]) : Panther);
    if (argc > 1 && string(argv[1]) == "join")
        return separate(false, argc > 2 ? stoi(argv[2]) : Panther);
    if (argc > 2 && string(argv[1]) == "accept") {
        acceptHero(stoi(argv[2]));
        return 0;
    }
    if (argc > 1 && string(argv[1]) == "effects") {
        testEffectRolls();
        return 0;
    }
    if (argc > 1 && string(argv[1]) == "matrix") {
        testEffectRolls();
        matrix();
        return 0;
    }
    rules();
    network();
    if (argc > 1)
        render();
}
