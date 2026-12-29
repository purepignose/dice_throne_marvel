#include "../core/game.h"
void Game::beginBands(int i) { bound[i] = countStatus(i, "bands") > 0; }
void Game::endBands() {
    for (int i : {0, 1}) {
        if (bound[i])
            p[i].setStatus("bands", 0);
        bound[i] = false;
    }
}
void Game::targetHero(int a, string title, function<void(int)> apply) {
    ask(a, title, {{"我方", [=] { apply(a); }}, {"对方", [=] { apply(1 - a); }}});
}
void Game::foresight(int i, int n) {
    p[i].lostStatus("foresight", n);
    int start = pile[i].hand.size();
    draw(i, n == 3 ? 3 : 2);
    vector<Option> opts;
    for (int k = start; k < int(pile[i].hand.size()); k++) {
        int id = pile[i].hand[k];
        for (bool top : {true, false}) {
            opts.push_back({cardInfo(heroes[i], id).name + (top ? " · 放顶" : " · 放底"), [=] {
                                auto &b = pile[i];
                                b.hand.erase(b.hand.begin() + k);
                                b.deck.insert(top ? b.deck.end() : b.deck.begin(), id);
                            }});
            opts.back().showCard(id, top ? "放回牌顶" : "放回牌底");
        }
    }
    ask(i, "预感 · 归还一张新抽到的牌", opts);
}
void Game::prepare(int a, int id, Task done) {
    book[a].push_back(id);
    noteCard("准备 " + cardInfo(Doctor, id).name, a, id);
    switch (id) {
    case 19:
        independent(1 - a, 1, done);
        return;
    case 20:
        add(a, "foresight");
        break;
    case 21:
        targetHero(a, "瓦尔托尔之汽 · 治疗 1", [=](int i) {
            p[i].healHP(1);
            done();
        });
        return;
    case 22:
        p[a].addCP(1);
        break;
    case 23: {
        vector<Option> opts = {{"不移除", done}};
        for (int i : {a, 1 - a}) {
            for (auto &[key, t] : tokens) {
                if (!t.removable || !countStatus(i, key))
                    continue;
                if (key == "seal") {
                    for (auto &[ability, label] : seals[i])
                        opts.push_back({p[i].name + " · 解封 " + label, [=, slot = ability] {
                                            seals[i].erase(slot);
                                            p[i].lostStatus("seal", 1);
                                            done();
                                        }, i, ability});
                    continue;
                }
                if (key == "trick" && !trickOwners[i].empty()) {
                    set<int> sources(trickOwners[i].begin(), trickOwners[i].end());
                    for (int source : sources) {
                        string label = p[i].name + " · 诡计多端";
                        if (sources.size() > 1)
                            label += "（来自" + p[source].name + "）";
                        opts.push_back({label, [=] {
                                            auto &owners = trickOwners[i];
                                            owners.erase(find(owners.begin(), owners.end(), source));
                                            p[i].lostStatus("trick", 1);
                                            done();
                                        }});
                    }
                    continue;
                }
                opts.push_back({p[i].name + " · " + t.name, [=, k = key] {
                                    if (k == "bands")
                                        bound[i] = false;
                                    p[i].lostStatus(k, 1);
                                    done();
                                }});
            }
            for (auto key : {energy, suit})
                if (countStatus(i, key))
                    opts.push_back({p[i].name + (key == energy ? " · 动能" : " · 战甲"), [=] {
                                        p[i].lostStatus(key, 1);
                                        done();
                                    }});
        }
        ask(a, "瓦图姆之风 · 移除状态", opts);
        return;
    }
    case 24:
        targetHero(a, "墨菲斯之雾 · 获得即视感", [=](int i) {
            add(i, "again");
            done();
        });
        return;
    case 25:
        add(1 - a, "bands");
        break;
    case 26:
        p[1 - a].cp = max(0, p[1 - a].cp - 1);
        break;
    }
    if (phase != Over)
        done();
}
// 0 从书中施放，1 从弃牌堆施放，2 从弃牌堆准备。每次回到父效果时重新枚举可选牌。
void Game::chooseSpell(int a, int zone, int left, Cards exclude, Task done, bool optional) {
    if (phase == Over)
        return;
    if (!left) {
        done();
        return;
    }
    auto &pool = zone ? pile[a].discarded : book[a];
    vector<Option> opts;
    for (int id : pool) {
        if (id < 19 || id > 27 || count(exclude.begin(), exclude.end(), id))
            continue;
        if (zone == 1 && id == 20)
            continue;
        opts.push_back({cardInfo(Doctor, id).name, [=] {
                            auto next = [=] {
                                auto used = exclude;
                                used.push_back(id);
                                chooseSpell(a, zone, left - 1, used, done);
                            };
                            if (zone == 2) {
                                auto &d = pile[a].discarded;
                                d.erase(find(d.begin(), d.end(), id));
                                prepare(a, id, next);
                            } else
                                cast(a, id, zone == 1, next);
                        }});
        opts.back().showCard(id, zone == 2 ? "准备法术" : "施放法术");
    }
    if (opts.empty()) {
        done();
        return;
    }
    if (optional)
        opts.push_back({"结束", done});
    ask(a,
        string(zone == 2 ? "从弃牌堆准备"
               : zone    ? "从弃牌堆施放"
                         : "维山帝之书 · 施放") +
            " · 剩余 " + to_string(left),
        opts);
}
void Game::cast(int a, int id, bool discarded, Task done) {
    // 弃牌堆施放时，只有写明「然后弃掉本卡」的法术才原地保留。
    // 法尔特之焰无论从何处施放，都需要移回手牌。
    auto &pool = discarded ? pile[a].discarded : book[a];
    auto it = find(pool.begin(), pool.end(), id);
    if (it == pool.end()) {
        done();
        return;
    }
    if (!discarded || id == 19)
        pool.erase(it);
    ++spellCount[a];
    lastSpell[a] = id;
    noteCard("施放 " + cardInfo(Doctor, id).name, a, id);
    auto finish = [=] {
        if (id == 19)
            pile[a].hand.push_back(id);
        else if (!discarded)
            pile[a].discarded.push_back(id);
        if (phase != Over)
            done();
    };
    auto &hit = exchange.incoming[1 - a];
    switch (id) {
    case 19:
        hit.modify(1, cardInfo(Doctor, id).name);
        break;
    case 20:
        chooseSpell(a, 1, 2, {}, finish);
        return;
    case 21:
        add(a, "foresight", 3);
        break;
    case 22:
        independent(1 - a, 3, finish);
        return;
    case 23:
        chooseSpell(a, 2, 1, {23}, finish, false);
        return;
    case 24:
        targetHero(a, "墨菲斯之雾 · 治疗 3", [=](int i) {
            p[i].healHP(3);
            finish();
        });
        return;
    case 25:
        if (hit.kind == Kind::Normal)
            hit.kind = Kind::Undefendable;
        break;
    case 26:
        hit.modify(3, cardInfo(Doctor, id).name);
        break;
    case 27:
        hit.modify(min(4, int(pile[a].hand.size())), cardInfo(Doctor, id).name);
        break;
    }
    finish();
}
void Game::eye(int a, Cards top, int left) {
    vector<Option> opts;
    if (left)
        for (int k = 0; k < int(top.size()); k++) {
            int id = top[k];
            if (id < 19 || id > 27)
                continue;
            auto rest = top;
            rest.erase(rest.begin() + k);
            opts.push_back({"准备 " + cardInfo(Doctor, id).name,
                            [=] { prepare(a, id, [=] { eye(a, rest, left - 1); }); }});
            opts.back().showCard(id, "准备法术");
        }
    auto finish = [=] {
        orderDeck(a, top, [=] {
            startAttack(10, Kind::Ultimate);
            chooseSpell(a, 0, 2, {}, [] {});
        });
    };
    if (opts.empty()) {
        finish();
        return;
    }
    opts.push_back({"结束准备", finish});
    ask(a, "全知之眼 · 从牌顶准备法术", opts);
}
