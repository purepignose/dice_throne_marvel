#include "../core/game.h"
namespace {
const bool initCaptain = [] {
    kits[Captain] = {{{"光子重拳 II", 2, 0},
                      {"心灵之光 II", 2, 2},
                      {"光子化 II", 2, 3},
                      {"超新星 II", 2, 5},
                      {"极光冲击 II", 2, 1},
                      {"光能鱼雷 II", 2, 4},
                      {"能量折射 II", 2, 7},
                      {"重兴旗鼓", 1},
                      {"光辉闪耀", 0},
                      {"心灵之力", 2},
                      {"超音速飞行", 1},
                      {"宇宙护盾", 0},
                      {"宇宙闪烁", 0},
                      {"光子冲击", 0},
                      {"王牌飞行员", 0}},
                     {"光子重拳", "极光冲击", "心灵之光", "光子化", "光能鱼雷", "超新星", "滚筒飞行",
                      "能量折射", "双星冲击"},
                     4};
    tokens["beam"] = {
        "宇宙光束",
        "攻击时掷两颗，选一颗增加伤害。每回合一次，通常不能花费本回合获得的光束。不能转移或移除。",
        Captain,
        2,
        10,
        false,
        false};
    tokens["flare"] = {"宇宙光耀", "维护时每枚对对方造成 1 点伤害，随后移除一枚。", Captain, 3, 9};
    tokens["light"] = {"光辉", "防御投掷时将一颗己方骰子改为 6。", Captain, 2, 23};
    return true;
}();
} // namespace
void Game::captainMoves(vector<Strings> &out) {
    int a = active, pht = 0, b = 0, s = 0;
    for (int f : natural()) {
        pht += f <= 3;
        b += f == 4 || f == 5;
        s += f == 6;
    }
    auto move = [&](int slot, string name = "", int sub = 0) {
        out.push_back(
            {"slot" + to_string(slot), to_string(sub), name.empty() ? kits[Captain].names[slot] : name});
    };
    if (pht >= 3)
        move(0, "", pht);
    if (pht >= 2 && b && s >= 2)
        move(1);
    if (pht >= 2 && s >= 2)
        move(2);
    if (straight() >= 4)
        move(3);
    if (straight() == 5)
        move(4);
    if (s >= 4)
        move(5);
    if (pht && b >= 3)
        move(6);
    if (s == 5)
        move(8);
    if (up(a, 2) && b >= 3 && s)
        move(2, "宇宙充能", 1);
    if (up(a, 5) && s >= 3)
        move(5, "星际穿梭", 1);
    if (up(a, 1) && b && s >= 2)
        move(1, "双星充能", 1);
    if (up(a, 4) && pht >= 2 && b >= 2)
        move(4, "直冲云霄", 1);
}
void Game::captainSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k);
    if (sub == 1) {
        if (k == 1 || k == 2 || k == 4)
            add(a, "light", k == 1 ? 1 : 2);
        if (k != 4)
            add(a, "flare", k == 1 ? 2 : 3);
        stage(After, a);
        return;
    }
    switch (k) {
    case 0:
        for (int f : faces)
            if (count(faces.begin(), faces.end(), f) >= 4 - u) {
                add(a, "flare");
                break;
            }
        startAttack(sub + 2 + u);
        break;
    case 1:
        if (u)
            add(a, "light");
        add(a, "beam");
        rollFor(a, 2, [this](Cards d) { startAttack(d[0] + d[1]); });
        break;
    case 2:
        add(a, "light");
        startAttack(4 + u, Kind::Pure);
        break;
    case 3:
        add(a, "light");
        startAttack(7 + 2 * u);
        break;
    case 4: {
        int old = countStatus(a, "beam");
        add(a, "beam");
        // 光能鱼雷 II 只放宽新光束的使用时机。保留实际获得回合，供超音速飞行判断。
        if (u && old < 2)
            flags[a]["torpedoBeam"] = 1;
        startAttack(7, Kind::Undefendable);
        break;
    }
    case 5:
    case 8:
        add(a, "beam");
        add(a, "light");
        add(a, "flare", 2);
        ultimate = k == 8;
        startAttack(ultimate ? 12 : 5 + 2 * u, ultimate ? Kind::Ultimate : Kind::Undefendable);
        break;
    case 6:
        rollFor(a, 2, [this, a](Cards d) {
            bool punch = false, star = false;
            for (int f : d) {
                punch |= f <= 3;
                star |= f == 6;
                if (f == 4 || f == 5)
                    add(a, "flare");
            }
            if (star)
                add(a, "beam");
            startAttack(6 + 2 * punch);
        });
        break;
    }
}
void Game::captainDefense(int d) {
    int stars = count(faces.begin(), faces.end(), 6),
        bolts = count(faces.begin(), faces.end(), 4) + count(faces.begin(), faces.end(), 5);
    counter(d, stars);
    exchange.incoming[d].block(stars, "防御骰");
    add(d, "flare", bolts / 2);
}
void Game::beam(int a, bool fresh) {
    auto &q = beamTurns[a];
    if (q.empty() || flags[a]["beam"])
        return;
    if (fresh)
        q.pop_back();
    else
        q.pop_front();
    p[a].lostStatus("beam", 1);
    flags[a]["beam"] = 1;
    rollFor(a, 2, "宇宙光束", [this, a](Cards v) {
        vector<Option> opts;
        for (int i = 0; i < int(v.size()); ++i) {
            int f = v[i];
            opts.push_back(
                {"攻击伤害 +" + to_string(f), [this, f, a] { exchange.incoming[1 - a].modify(f, "宇宙光束"); }});
            opts.back().diceMask = 1 << i;
        }
        ask(a, "宇宙光束 · 选择一颗骰子", opts);
    });
}
void Game::captainActions(int a) {
    if (phase == Defense && a == roller && countStatus(a, "light") && bursts.empty()) {
        for (int i = 0; i < int(faces.size()); i++)
            if (faces[i] != 6) {
                offerCost("light", 1, "光辉 · 骰 " + to_string(i + 1) + " 改为 6", [this, i, a] {
                    faces[i] = 6;
                    p[a].lostStatus("light", 1);
                });
                actions.back().diceMask = 1 << i;
                actions.back().targetFace = 6;
            }
    }
    auto &hit = exchange.incoming[1 - a];
    const auto &q = beamTurns[a];
    if (active == a && (phase == Attack || phase == Defense || phase == Final) && bursts.empty() &&
        hit.attack && hit.amount > 0 && hit.kind != Kind::Pure && hit.kind != Kind::Collateral &&
        !flags[a]["beam"] && !q.empty() && (q.front() < turn || flags[a]["torpedoBeam"])) {
        bool fresh = q.front() == turn;
        offerCost("beam", 1, "宇宙光束 · 掷二选一", [this, a, fresh] { beam(a, fresh); });
    }
}
void Game::captainCard(int a, int id, bool options, vector<Move> &out, Move m) {
    if (options) {
        bool main = a == active && bursts.empty() && !rollDone && (phase == Main || phase == After);
        if (id == 27 && main) {
            for (int n = 1; n <= min(p[a].cp, 3); n++)
                out.push_back({id, "花费 " + to_string(n) + " CP", n});
            return;
        }
        if (id == 31 && (bursts.empty() ? phase == Final && exchange.incoming[a].preventable()
                                        : a != bursts.front() && burstTotal() > 0)) {
            for (int n = 1; n <= countStatus(a, "light"); n++)
                out.push_back({id, "消耗 " + to_string(n) + " 光辉", n});
            return;
        }
        const auto &hit = exchange.incoming[1 - a];
        if ((main && (id == 26 || id == 28 || id == 33)) || id == 32 ||
            (id == 29 && active == a && (phase == Attack || phase == Defense || phase == Final) &&
             !flags[a]["beam"] && !beamTurns[a].empty() && beamTurns[a].back() == turn && hit.attack &&
             hit.amount > 0 && hit.kind != Kind::Pure && hit.kind != Kind::Collateral) ||
            (id == 30 && phase == Final && a != active && exchange.incoming[a].attack &&
             exchange.incoming[a].preventable()))
            out.push_back({id, "打出"});
        return;
    }
    if (id == 27) {
        p[a].spendCP(m.x);
        add(a, "flare", m.x);
    } else if (id == 28)
        add(a, "beam");
    else if (id == 29)
        beam(a, true);
    else if (id == 31) {
        p[a].lostStatus("light", m.x);
        if (bursts.empty())
            exchange.incoming[a].block(3 * m.x, cardInfo(heroes[a], id).name);
        else
            burstDamage = max(0, burstDamage - 3 * m.x);
    } else if (id == 32)
        add(a, "light");
    else
        rollFor(a, 1, cardInfo(heroes[a], id).name, [this, a, id](Cards v) {
            int f = v[0];
            if (id == 33) {
                if (f == 6) {
                    add(a, "beam");
                    add(a, "flare");
                } else
                    draw(a, 1);
            } else if (id == 30) {
                if (f <= 3)
                    exchange.incoming[a].block(2, cardInfo(heroes[a], id).name);
                else
                    add(a, f == 6 ? "beam" : "flare");
            } else {
                add(a, f <= 3 ? "flare" : f == 6 ? "beam" : "light");
                if (f != 6)
                    draw(a, 1);
            }
        });
}
