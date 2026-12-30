#include "game.h"
#include <algorithm>
using namespace std;

bool Game::canSell() const {
    if (actor != active || rollDone || maintaining || !bursts.empty() || extraCard || inReply())
        return false;
    return phase == Main || phase == After || (phase == Discard && pile[active].hand.size() > 6);
}

// 只把当前合法的目标和费用组合提供给客户端。二次改骰沿用同一张牌。
void Game::cardMoves(vector<Move> &out, int id) {
    int a = actor;
    bool main = !rollDone && bursts.empty() && a == active && (phase == Main || phase == After);
    auto add = [&](string label = "打出", int x = 0, int y = 0) { out.push_back({id, label, x, y}); };
    if (canSell())
        add(saleLabel(a), -1);
    if (!extraCard && p[a].cp < cost[id])
        return;
    bool action = id <= 4 || (id >= 19 && id <= 28) || id == 33;
    bool orange = (id >= 10 && id <= 18) || id == 29 || id == 30;
    if (id == 10 && !bursts.empty() && (maintaining || phase < Roll || phase > Final))
        return;
    if (action && !main)
        return;
    if (orange && (rollDone || bursts.empty()) && !rollPhase())
        return;
    bool editing = diceOpen();
    bool defense = !rollDone && bursts.empty() && phase == Final;
    bool modifying = bursts.empty() && (phase == Attack || phase == Final) && a == active;
    auto &b = p[a];
    if (id == 1 || id == 2 || id == 4 || id == 7) {
        for (int i = 0; i < 2; i++) {
            int key = 2;
            bool found = false;
            for (auto &[name, t] : tokens) {
                if (p[i].hasStatus(name) && t.removable) {
                    found = true;
                    if (name == "trick" && id != 2 && !trickOwners[i].empty()) {
                        for (int src : set<int>(trickOwners[i].begin(), trickOwners[i].end()))
                            add(p[i].name + " · 诡计多端 · 来源" + p[src].name, i, 2000 + src);
                    } else if (name == "seal" && (id == 4 || id == 7)) {
                        int index = 0;
                        for (auto &[ability, label] : seals[i])
                            add(p[i].name + " · 解封 " + label, i, 1000 + index++);
                    } else if (id != 2 &&
                               (id != 1 || (t.movable &&
                                            ((name != "bomb1" && name != "bomb2") ||
                                             countStatus(1 - i, "bomb1") + countStatus(1 - i, "bomb2") < 2))))
                        add(p[i].name + " · " + t.name, i, key);
                }
                key++;
            }
            if (id == 2) {
                if (found || p[i].hasStatus(energy) || p[i].hasStatus(suit))
                    add(p[i].name + " · 全部", i);
                continue;
            }
            if (p[i].hasStatus(energy))
                add(p[i].name + " · 1 动能", i, 0);
            if (id != 1 && p[i].hasStatus(suit))
                add(p[i].name + " · 战甲", i, 1);
        }
    } else if (id == 8 || id == 11 || id == 12 || id == 13 || id == 14 || id == 16 || id == 18) {
        if (!editing || faces.empty() || (id == 11 && faces.size() < 2))
            return;
        if ((id == 12 || id == 14 || id == 18) && roller != a)
            return;
        if (id == 16 && roller == a)
            return;
        for (int i = 0; i < int(faces.size()); i++) {
            string name = "骰 " + to_string(i + 1) + "  ";
            if (id == 11 && extraCard && i == firstDie)
                continue;
            if (id == 12 || id == 16) {
                add(name + "重投", i);
                continue;
            }
            for (int v = 1; v <= 6; v++) {
                if (v == faces[i])
                    continue;
                if (id == 8 && abs(v - faces[i]) != 1)
                    continue;
                if (id == 18 && v != 6)
                    continue;
                if (id == 14 && !count(faces.begin(), faces.end(), v))
                    continue;
                add(name + "改为 " + to_string(v), i, v);
            }
        }
    } else if (id == 10 || id == 31) {
        if (id == 31 && !b.hasStatus(suit))
            return;
        if (!bursts.empty()) {
            int t = 1 - bursts.front();
            if ((id == 10 || a == t) && burstTotal())
                add("保护" + p[t].name, t);
        } else if (defense) {
            for (int i = 0; i < 2; i++)
                if ((id == 10 || i == a) && exchange.incoming[i].preventable())
                    add("保护" + p[i].name, i);
        }
    } else if (id == 15) {
        if (bursts.empty() && (phase == Roll || phase == Declare))
            add("增加进攻投掷");
    } else if (id == 17) {
        if (bursts.empty() && phase == Defense)
            add("增加防御投掷");
    } else if (id == 27 || id == 32) {
        if (b.getStatus(energy) >= 2 && (id == 27 || !b.hasStatus(suit)))
            add();
    } else if (id == 29) {
        if (modifying && phase == Attack && exchange.incoming[1 - a].canDefend())
            add();
    } else if (id == 30) {
        if (modifying)
            add();
    } else
        add();
}
void Game::edit(int id, int x, int y, const string &source) {
    int before = faces[x];
    faces[x] = y;
    if (!y)
        spinning = 1 << x;
    else if (!source.empty())
        note(source + " · 骰 " + to_string(x + 1) + "   " + to_string(before) + " → " + to_string(y));
    else
        note("骰 " + to_string(x + 1) + " 变为 " + to_string(faces[x]));
    if (!rollDone && phase == Declare)
        changed = true;
    if (extraCard)
        extraCard = 0;
    else if (id == 11 || id == 12) {
        extraCard = id;
        firstDie = x;
    }
}
void Game::play(Move m) {
    int id = m.group, a = actor, x = m.x;
    auto &cards = pile[a];
    auto &b = p[a];
    if (extraCard) {
        edit(id, x, m.y);
        return;
    }
    if (rollDone && id>=19 && isInstant(heroes[a],id) && !editsDie(heroes[a],id))
        suspendRoll();
    cards.hand.erase(find(cards.hand.begin(), cards.hand.end(), id));
    lastPlayer = a;
    CardDef def = cardInfo(heroes[a], id);
    if (x == -1) {
        cards.discarded.push_back(id);
        fireEvent(new GainCP(&b, 1));
        sold = id;
        noteCard(b.name + "出售 " + def.name, a, id);
        return;
    }
    fireEvent(new SpendCP(&b, fee(a, id)));
    played = id;
    noteCard(b.name + "打出 " + def.name, a, id);
    if (!bursts.empty() && id == 29 && (heroes[a] == Thor || heroes[a] == Widow)) {
        if (heroes[a] == Thor)
            b.lostStatus("bolt", 2);
        burstDamage = 0;
        cards.discarded.push_back(id);
        return;
    }
    if (heroes[a] != Panther && id >= 19) {
        if (def.slot >= 0) {
            install(a, id, true);
        } else {
            // 执行完成后才进入弃牌堆，避免牌库打空时抽回正在使用的牌。
            if (heroes[a] != Doctor || id > 27)
                resolvingCards[a].push_back(id);
            std::vector<Move> temp;
            actor = phaseOwner();
            specialCard(a, id, false, temp, m);
        }
        return;
    }
    if (id >= 19 && id <= 26) {
        cards.upgrades.insert(id);
        if (id == 25) {
            b.limits[energy] = 7;
            if (b.getStatus(energy) >= 7)
                gain(a, 1);
        }
        return;
    }
    if (id == 3 || id == 28 || id == 30 || id == 33) {
        rollingCard = id;
        rollFor(a, id == 30 ? 5 : 1, def.name, [=](Cards results) { finishCardRoll(a, id, results); });
        return;
    }
    if ((id == 1 || id == 4 || id == 7) && m.y >= 2) {
        if (m.y >= 2000) {
            auto &owners = trickOwners[x];
            owners.erase(find(owners.begin(), owners.end(), m.y - 2000));
            p[x].lostStatus("trick", 1);
            if (id == 1)
                trick(1 - x, 1, m.y - 2000);
            cards.discarded.push_back(id);
            return;
        }
        if (m.y >= 1000) {
            seals[x].erase(next(seals[x].begin(), m.y - 1000));
            p[x].lostStatus("seal", 1);
            cards.discarded.push_back(id);
            return;
        }
        auto it = next(tokens.begin(), m.y - 2);
        if (it->first == "seal" && !seals[x].empty())
            seals[x].erase(seals[x].begin());
        if (it->first == "trick" && !trickOwners[x].empty()) {
            int src = trickOwners[x].front();
            trickOwners[x].pop_front();
            if (id == 1)
                trick(1 - x, 1, src);
        }
        if (it->first == "bands")
            bound[x] = false;
        if (it->first=="chi") spendChi(x,1);
        else p[x].lostStatus(it->first, 1);
        if (id == 1 && it->first != "trick")
            add(1 - x, it->first);
        cards.discarded.push_back(id);
        return;
    }
    switch (id) {
    case 1:
        p[x].lostStatus(energy, 1);
        gain(1 - x, 1);
        break;
    case 2:
        bound[x] = false;
        flags[x].erase("freshChi");
        seals[x].clear();
        trickOwners[x].clear();
        for (auto &[key, t] : tokens)
            if (t.removable)
                p[x].setStatus(key, 0);
        p[x].setStatus(energy, 0);
        p[x].setStatus(suit, 0);
        break;
    case 4:
    case 7:
        p[x].lostStatus(m.y ? suit : energy, 1);
        break;
    case 5:
        draw(a, 3);
        break;
    case 6:
        draw(a, 2);
        break;
    case 8:
    case 11:
    case 12:
    case 13:
    case 14:
    case 16:
    case 18:
        edit(id, x, m.y);
        break;
    case 9:
        b.addCP(2);
        break;
    case 10:
    case 31:
        if (id == 31)
            b.lostStatus(suit, 1);
        if (bursts.empty())
            exchange.incoming[x].block(6, def.name);
        else
            burstDamage = 0;
        break;
    case 15:
        rolls++;
        if (phase == Declare)
            changed = true;
        break;
    case 17:
        defRolls++;
        break;
    case 27:
        b.lostStatus(energy, 2);
        b.addCP(3);
        break;
    case 29:
        exchange.incoming[1 - a].kind = Kind::Undefendable;
        break;
    case 32:
        b.lostStatus(energy, 2);
        armor(a);
        break;
    }
    cards.discarded.push_back(id);
}
void Game::finishCardRoll(int a, int id, const Cards &results) {
    rollingCard = 0;
    if (id == 3)
        p[a].addCP((results[0] + 1) / 2);
    if (id == 28)
        gain(a, (results[0] + 1) / 2);
    if (id == 33) {
        if (results[0] == 6)
            gain(a, 4);
        else
            draw(a, 1);
    }
    if (id == 30) {
        int bonus = count_if(results.begin(), results.end(), [](int f) { return f <= 3; });
        exchange.incoming[1 - a].modify(bonus, cardName[id]);
        note("坚定不移  伤害 +" + to_string(bonus));
    } else
        note(cardName[id] + " 掷出 " + to_string(results[0]));
    pile[a].discarded.push_back(id);
    stage(phase, active);
}
