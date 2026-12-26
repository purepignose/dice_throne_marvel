#include "../core/game.h"
namespace {
const bool initThor = [] {
    kits[Thor] = {{{"雷神之锤 II", 0, 0},
                   {"雷神之锤 III", 2, 0},
                   {"驱雷策电 II", 2, 2},
                   {"连锁闪电 II", 2, 1},
                   {"奥丁之力 II", 2, 6},
                   {"雷轰电掣 II", 2, 3},
                   {"雷霆之力 II", 2, 4},
                   {"瓶中闪电 II", 2, 5},
                   {"雷电之轮 II", 2, 7},
                   {"当之无愧", 1},
                   {"无懈可击", 2},
                   {"不屈的意志", 2},
                   {"挥锤时刻", 0},
                   {"雷霆万钧", 1},
                   {"风暴来袭", 0},
                   {"彩虹桥", 0}},
                  {"雷神之锤", "连锁闪电", "驱雷策电", "雷轰电掣", "雷霆之力", "瓶中闪电", "奥丁之力",
                   "雷电之轮", "为了阿斯加德"},
                  3};
    tokens["hammer"] = {
        "妙尔尼尔", "飞掷造成独立 1 点伤害，召回获得驭电。主动移动需弃一张牌。", Thor, 2, 20, false, false};
    tokens["bolt"] = {"驭电", "强化雷神能力，主要阶段每回合可花费四枚抽一张牌。", Thor, 4, 15};
    tokens["break"] = {"破防", "结束进攻投掷时可花费并掷骰，4 或 5 将攻击改为不可防御。", Thor, 2, 16};
    return true;
}();
} // namespace
void Game::hammer(int a, int bonus) {
    int from = away[a] ? 1 - a : a;
    p[from].lostStatus("hammer", 1);
    p[1 - from].gotStatus("hammer", 1);
    away[a] = !away[a];
    ++hammerMoves[a];
    note(p[a].name + (away[a] ? " 飞掷妙尔尼尔" : " 召回妙尔尼尔"));
    if (away[a]) {
        flags[a]["throws"]++;
        independent(1 - a, 1);
    } else if (countStatus(a, "bolt") == 4) {
        // 挥锤时刻的额外驭电和召回一起处理，满层时只询问一次。
        add(a, "bolt", 1 + bonus);
    } else {
        add(a, "bolt");
        if (bonus)
            add(a, "bolt", bonus);
    }
}
void Game::throwsOf(int a, int times, Task done) {
    if (!times) {
        done();
        return;
    }
    ask(a, "妙尔尼尔 · 剩余 " + to_string(times) + " 次",
        {{away[a] ? "召回" : "飞掷",
          [=] {
              hammer(a);
              afterDamage([=] { throwsOf(a, times - 1, done); });
          }},
         {"结束移动", done}});
}
void Game::thorActions(int a) {
    if (heroes[a] == Thor && bursts.empty() && !rollingCard) {
        for (int id : pile[a].hand)
            offer(string(away[a] ? "召回" : "飞掷") + " · 弃 " + cardInfo(Thor, id).name, [=] {
                auto &b = pile[a];
                b.hand.erase(find(b.hand.begin(), b.hand.end(), id));
                b.discarded.push_back(id);
                hammer(a);
            });
    }
    if (a != active)
        return;
    if (countStatus(a, "bolt") == 4 && !flags[a]["charge"] && (phase == Main || phase == After))
        offerCost("bolt", 4, "花费 4 驭电抽 1 张", [=] {
            flags[a]["charge"] = 1;
            p[a].lostStatus("bolt", 4);
            draw(a, 1);
        });
    if (phase == Attack && exchange.incoming[1 - a].canDefend() && countStatus(a, "break"))
        offerCost("break", 1, "破防 · 掷出 4 或 5", [=] {
            p[a].lostStatus("break", 1);
            rollFor(a, 1, [=](Cards d) {
                if (d[0] == 4 || d[0] == 5)
                    exchange.incoming[1 - a].kind = Kind::Undefendable;
            });
        });
}
void Game::thorMoves(vector<Strings> &out) {
    int a = active, h = 0, r = 0, b = 0;
    for (int f : natural()) {
        h += f <= 3;
        r += f == 4 || f == 5;
        b += f == 6;
    }
    auto mv = [&](int k, int v = 0, string title = "") {
        out.push_back({"slot" + to_string(k), to_string(v), title.empty() ? kits[Thor].names[k] : title});
    };
    if (h >= 3)
        mv(0, h);
    if (h >= 3 && b == 2)
        mv(1);
    if (h && r >= 2 && b)
        mv(2);
    if (straight() >= 4)
        mv(3);
    if (straight() == 5)
        mv(4);
    if (b >= 4)
        mv(5);
    if (h >= 2 && r >= 3)
        mv(6);
    if (b == 5)
        mv(8);
    if (up(a, 2) && h >= 2 && b >= 2)
        mv(2, 1, "电闪雷鸣");
    if (up(a, 4) && r >= 3)
        mv(4, 1, "阿斯加德神力");
    if (up(a, 5) && b >= 3)
        mv(5, 1, "连锁锤击");
}
void Game::odin(int a, bool retry) {
    rollFor(a, 5, [=](Cards d) {
        auto apply = [=] {
            int h = 0, b = 0;
            for (int f : d) {
                h += f <= 3;
                b += f == 6;
            }
            if (h >= 2)
                hammer(a);
            afterDamage([=] {
                if (5 - h - b >= 2)
                    p[a].addCP(1);
                add(a, "bolt", b);
                startAttack(5 + up(a, 6) + countStatus(a, "bolt"));
            });
        };
        if (retry)
            ask(a, "奥丁之力 · 是否重投全部？", {{"保留", apply}, {"重投", [=] { odin(a, false); }}});
        else
            apply();
    });
}
void Game::thorSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k);
    if (sub == 1) {
        if (k == 2) {
            add(a, "bolt", 2);
            startAttack(6);
        }
        if (k == 4) {
            p[a].healHP(4);
            stage(After, a);
        }
        if (k == 5)
            throwsOf(a, 6, [=] { stage(After, a); });
        return;
    }
    switch (k) {
    case 0: {
        bool third = pile[a].has(20);
        if (u || !away[a])
            hammer(a);
        afterDamage([=] {
            if (u)
                for (int f : faces)
                    if (count(faces.begin(), faces.end(), f) >= 4 - third) {
                        add(a, "bolt");
                        break;
                    }
            startAttack(sub + 1 + u + (sub == 5 && (!u || third)));
        });
        break;
    }
    case 1:
        rollFor(a, 3 + u, [=](Cards v) {
            vector<Option> opts;
            for (int i = 0; i < int(v.size()); i++)
                for (int j = 0; j < i; j++) {
                    int sum = v[i] + v[j];
                    opts.push_back({to_string(v[i]) + " + " + to_string(v[j]) + " = " + to_string(sum),
                                    [=] { independent(1 - a, 2 + u, [=] { startAttack(sum); }); }});
                }
            ask(a, "连锁闪电 · 选择两颗", opts);
        });
        break;
    case 2:
        add(a, "break", 2);
        p[a].healHP(2 + u);
        if (away[a]) {
            hammer(a);
            independent(1 - a, 3 + u);
        } else
            add(a, "bolt", 3);
        afterDamage([=] { stage(After, a); });
        break;
    case 3:
        if (u)
            hammer(a);
        afterDamage([=] {
            if (u || !away[a])
                add(a, "bolt");
            startAttack(u || away[a] ? 9 : 7);
        });
        break;
    case 4:
        hammer(a);
        afterDamage([=] {
            add(a, "bolt", 2);
            startAttack(10 + 2 * u);
        });
        break;
    case 5:
        throwsOf(a, 2 + u, [=] {
            add(a, "break", 2);
            startAttack(7 + u + countStatus(a, "bolt"));
        });
        break;
    case 6:
        odin(a, u);
        break;
    case 8:
        ultimate = true;
        add(a, "break");
        throwsOf(a, 4, [=] { startAttack(14, Kind::Ultimate); });
        break;
    }
}
void Game::thorDefense(int d) {
    int n = 0, r = 0;
    for (int f : natural()) {
        n += f <= 3;
        r += f == 4 || f == 5;
    }
    exchange.incoming[d].block(2 * r, "防御骰");
    add(d, "bolt", up(d, 7) ? int(faces.size()) - n - r : int(n + r < int(faces.size())));
    if (n >= 2)
        hammer(d);
    if (n >= 4 && up(d, 7))
        afterDamage([=] { hammer(d); });
}
void Game::thorCard(int a, int id, bool options, vector<Move> &out, Move m) {
    auto &hit = exchange.incoming[a];
    if (options) {
        if (id == 28 && a == roller && (phase == Roll || phase == Defense || phase == Declare)) {
            for (int k = 0; k < int(faces.size()); k++)
                for (int f : {4, 5})
                    if (faces[k] != f)
                        out.push_back({id, "骰 " + to_string(k + 1) + " 改为 " + to_string(f), k, f});
        } else if ((id == 29 && phase == Final && hit.preventable() && countStatus(a, "bolt") >= 2) ||
                   (id == 30 && phase == Final && hit.attack && hit.preventable() &&
                    hit.total() >= p[a].hp) ||
                   (id == 31 && away[a]) || id == 32 || (id == 33 && flags[a]["throws"] >= 2) ||
                   (id == 34 && a == active && (phase == Main || phase == After)))
            out.push_back({id, "打出"});
        return;
    }
    if (id == 28)
        edit(id, m.x, m.y);
    if (id == 29) {
        p[a].lostStatus("bolt", 2);
        hit.cancel(cardInfo(heroes[a], id).name);
    }
    if (id == 30)
        rollFor(a, 1, [=](Cards v) {
            if (v[0] == 4 || v[0] == 5)
                exchange.incoming[a].survivor = &p[a];
        });
    if (id == 31) {
        hammer(a, 1);
        p[a].addCP(1);
    }
    if (id == 32) {
        draw(a, 1);
        add(a, "bolt", 2);
    }
    if (id == 33) {
        draw(a, 1);
        p[a].addCP(1);
        add(a, "break");
        add(a, "bolt");
    }
    if (id == 34)
        rollFor(a, 1, [=](Cards v) {
            draw(a, 1);
            if (v[0] == 6) {
                add(a, "break");
                add(a, "bolt", 2);
            }
        });
}
