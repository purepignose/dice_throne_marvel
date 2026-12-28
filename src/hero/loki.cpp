#include "../core/game.h"
namespace {
const bool initLoki = [] {
    kits[Loki] = {{{"嘲弄 II", 2, 0},
                   {"戏谑 II", 2, 2},
                   {"淆乱 II", 2, 6},
                   {"中伤 II", 2, 1},
                   {"蛊惑 II", 2, 3},
                   {"跪下 II", 2, 4},
                   {"恍悟 II", 2, 5},
                   {"时局转换 II", 3, 7},
                   {"看我洛大的双眼", 1},
                   {"多美好啊", 1},
                   {"欺天诳地", 1},
                   {"玩火的丑角", 1},
                   {"智谋过人", 0},
                   {"食言", 2},
                   {"小小的恶作剧", 0}},
                  {"嘲弄", "中伤", "戏谑", "蛊惑", "跪下", "恍悟", "淆乱", "时局转换", "崇高使命"},
                  1};
    tokens["illusion"] = {"幻象", "被攻击时安排三张幻象牌，让对手翻开一张。", Loki, 2, 17, false};
    tokens["seal"] = {"封印", "封住一项进攻技能，持续至持有者的进攻投掷结束。", Loki, 3, 25, false};
    tokens["trick"] = {"诡计多端", "维护时逐枚掷骰，2–5 由标记原主人选择效果。伤害和治疗合并结算。", Loki, 2,
                       6};
    return true;
}();
} // namespace
void Game::lokiActions(int a) {
    if (a != active && bursts.empty() && (phase == Attack || phase == Defense || phase == Final) &&
        countStatus(a, "illusion") && !flags[a]["illusionDone"] && exchange.incoming[a].attack &&
        exchange.incoming[a].preventable())
        offerCost("illusion", 1, "幻象 · 布置三张牌", [=] { illusion(a); });
}
void Game::lokiMoves(vector<Strings> &out) {
    int a = active, h = 0, r = 0, b = 0, s = 0;
    for (int f : natural()) {
        h += f <= 2;
        r += f == 3 || f == 4;
        b += f == 5;
        s += f == 6;
    }
    auto mv = [&](int k, int v = 0, string name = "") {
        out.push_back({"slot" + to_string(k), to_string(v), name.empty() ? kits[Loki].names[k] : name});
    };
    if (h >= 3)
        mv(0, h);
    if (h && r && b && s)
        mv(1);
    if (b >= 2)
        mv(2, b);
    if (straight() >= 4)
        mv(3);
    if (straight() == 5)
        mv(4);
    if (s >= 4)
        mv(5);
    if (h >= 2 && r >= 2)
        mv(6);
    if (s == 5)
        mv(8);
    if (up(a, 6) && r >= 3)
        mv(6, 1, "妄语者的礼物");
    if (up(a, 4) && r >= 2 && b)
        mv(4, 1, "诡辞欺世");
    if (up(a, 5) && s >= 3)
        mv(5, 1, "你被耍了");
}
void Game::lokiSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k);
    if (sub == 1) {
        if (k == 6) {
            stage(After, a);
            distribute(a, 3);
        } else {
            if (k == 5)
                add(a, "illusion");
            startAttack(3, Kind::Undefendable);
            if (k == 4)
                seal(a, 2);
        }
        return;
    }
    switch (k) {
    case 0:
        if (u)
            for (int f : faces)
                if (count(faces.begin(), faces.end(), f) >= 3) {
                    trick(a, 1, a);
                    break;
                }
        startAttack(sub + 3 + u);
        break;
    case 1:
        if (p[1 - a].hp > p[a].hp) {
            add(a, "illusion");
            startAttack(7 + u);
        } else {
            startAttack(5 + u, Kind::Undefendable);
            distribute(a, 2, false);
        }
        if (u)
            seal(a, 1);
        break;
    case 2:
        draw(a, 1);
        add(a, "illusion");
        stage(After, a);
        if (u && sub >= 3)
            distribute(a, 3);
        else
            trick(a, 1 + u, a);
        break;
    case 3:
        trick(a, 1, a);
        startAttack(7 + 2 * u);
        break;
    case 4:
        rollFor(a, 3 + u, [=](Cards v) {
            int n = 0;
            bool r = false, b = false, s = false;
            for (int f : v) {
                n += f <= 2;
                r |= f == 3 || f == 4;
                b |= f == 5;
                s |= f == 6;
            }
            if (r)
                trick(a, 1, a);
            if (b)
                draw(a, 1);
            if (s)
                add(a, "illusion");
            startAttack(8 + u + n);
        });
        break;
    case 5:
        add(a, "illusion");
        startAttack(7 + u, Kind::Undefendable);
        seal(a, 2 + u);
        break;
    case 6:
        startAttack(7 + u);
        seal(a, 2);
        break;
    case 8:
        ultimate = true;
        add(a, "illusion");
        startAttack(10, Kind::Ultimate);
        distribute(a, 4, false);
        seal(a, 3);
        break;
    }
}
void Game::lokiDefense(int d) {
    bool h = false, r = false, b = false, s = false;
    for (int f : faces) {
        h |= f <= 2;
        r |= f == 3 || f == 4;
        b |= f == 5;
        s |= f == 6;
    }
    if (r)
        trick(d, 1, d);
    if (b)
        draw(d, 1);
    if (s)
        add(d, "illusion");
    if (h)
        seal(d, 1);
}
void Game::lokiCard(int a, int id, bool options, vector<Move> &out, Move m) {
    if (options) {
        bool main = a == active && (phase == Main || phase == After);
        if (main && (id == 27 || id == 28 || id == 32 || id == 33))
            out.push_back({id, "打出"});
        if (main && id == 28 && p[a].cp >= 3)
            out.push_back({id, "额外 2 CP · 获得两枚", 2});
        if ((id == 29 || id == 30) && active == a && (phase == Attack || phase == Final))
            out.push_back({id, "打出"});
        if (id == 31)
            for (int i : {0, 1})
                if (countStatus(i, "trick"))
                    out.push_back({id, p[i].name, i});
        return;
    }
    if (id == 27)
        seal(a, 3);
    if (id == 28) {
        p[a].spendCP(m.x);
        add(a, "illusion", m.x ? 2 : 1);
    }
    if (id == 29) {
        flags[a]["lie"] = 1;
        rollFor(a, 4, cardInfo(heroes[a], id).name, [=](Cards v) {
            int n = 0;
            bool b = false, s = false;
            for (int f : v) {
                n += f <= 2;
                b |= f == 5;
                s |= f == 6;
            }
            exchange.incoming[1 - a].modify(n, cardInfo(heroes[a], id).name);
            if (b)
                trick(1 - a, 1, a);
            if (s)
                trick(a, 1, a);
        });
    }
    if (id == 30)
        exchange.incoming[1 - a].modify(flags[a]["lie"] ? 4 : 2, cardInfo(heroes[a], id).name);
    if (id == 31) {
        int i = m.x;
        auto spend = [=](int owner) {
            auto &sources = trickOwners[i];
            auto it = find(sources.begin(), sources.end(), owner);
            if (it != sources.end())
                sources.erase(it);
            p[i].lostStatus("trick", 1);
            rollFor(i, 1, cardInfo(heroes[a], id).name, [=](Cards v) {
                if (v[0] == 6)
                    p[i].addCP(4);
                else
                    trickChoice(owner, i, 3, [] {});
            });
        };
        set<int> sources(trickOwners[i].begin(), trickOwners[i].end());
        if (sources.size() <= 1)
            spend(sources.empty() ? a : *sources.begin());
        else {
            vector<Option> opts;
            for (int owner : sources)
                opts.push_back({"移除来自" + p[owner].name + "的标记", [=] { spend(owner); }});
            ask(i, "智谋过人 · 选择移除的诡计多端", opts);
        }
    }
    if (id == 32) {
        vector<Option> opts;
        for (int c : pile[a].deck)
            if (cardInfo(Loki, c).cp <= 2) {
                opts.push_back({cardInfo(Loki, c).name, [=] {
                                    showToOpponent(a, {c}, "食言 · 展示检索牌", [=] {
                                        auto &b = pile[a];
                                        b.deck.erase(find(b.deck.begin(), b.deck.end(), c));
                                        b.hand.push_back(c);
                                        shuffle(b.deck.begin(), b.deck.end(), rng);
                                    });
                                }});
                opts.back().showCard(c, "展示并拿取");
            }
        ask(a, "食言 · 检索费用不超过 2 的牌", opts);
    }
    if (id == 33)
        rollFor(a, 1, cardInfo(heroes[a], id).name, [=](Cards v) {
            if (v[0] == 6) {
                add(a, "illusion");
                seal(a, 3);
            } else
                draw(a, 1);
        });
}
