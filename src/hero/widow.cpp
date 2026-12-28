#include "../core/game.h"
namespace {
const bool initWidow = [] {
    kits[Widow] = {{{"双棍突击 II", 1, 0},
                    {"潜入 II", 2, 2},
                    {"寡妇护手 II", 2, 1},
                    {"侵入 II", 1, 3},
                    {"复仇 II", 2, 4},
                    {"格斗 II", 2, 5},
                    {"破坏 II", 2, 7},
                    {"红房子训练 II", 2, 6},
                    {"诡诈", 2},
                    {"卧底任务", 2},
                    {"躲避", 1},
                    {"妨害", 1},
                    {"反击", 0},
                    {"集结", 1},
                    {"烟幕", 0}},
                   {"双棍突击", "寡妇护手", "潜入", "侵入", "复仇", "格斗", "红房子训练", "破坏", "寡妇之怒"},
                   3};
    tokens["covert"] = {
        "隐蔽行动", "主要阶段每回合一次，免费放置手牌升级或查看牌顶 3 张。若没有升级牌，可展示这组牌，检索并展示 1 张升级牌，加入手牌后洗牌。否则自行重排。", Widow, 3, 11, false, false};
    tokens["agile"] = {"敏捷", "受到伤害时掷 1–3，防止一半伤害，向上取整。", Widow, 2, 5};
    tokens["bomb1"] = {"定时炸弹 01", "维护掷 6 拆除，否则受到独立 4 点伤害。", Widow, 2, 27};
    tokens["bomb2"] = {"定时炸弹 02", "维护掷 6 拆除，否则翻至 01。", Widow, 2, 26};
    return true;
}();
} // namespace
void Game::bomb(int a) {
    int i = 1 - a;
    if (countStatus(i, "bomb1") + countStatus(i, "bomb2") < 2)
        add(i, pile[a].upgrades.size() >= 6 ? "bomb1" : "bomb2");
}
void Game::tickBombs(int i) {
    int n = countStatus(i, "bomb1");
    p[i].setStatus("bomb1", countStatus(i, "bomb2"));
    p[i].setStatus("bomb2", 0);
    while (n-- && phase != Over) {
        ++detonations[i];
        independent(i, 4);
    }
}
void Game::defuse(int i, int one, int two) {
    if (phase == Over)
        return;
    if (!one && !two) {
        continueMaintenance(i);
        return;
    }
    ask(i, one ? "定时炸弹 01 · 掷 6 拆除" : "定时炸弹 02 · 掷 6 拆除",
        {{"投掷拆弹骰", [=] {
              rollFor(i, 1, "定时炸弹", [=](Cards v) {
                  p[i].lostStatus(one ? "bomb1" : "bomb2", 1);
                  auto nextBomb = [=] { defuse(i, max(0, one - 1), two - !one); };
                  if (v[0] != 6) {
                      if (one) {
                          ++detonations[i];
                          independent(i, 4, nextBomb);
                          return;
                      }
                      add(i, "bomb1");
                  }
                  nextBomb();
              });
          }}});
}
void Game::install(int i, int id, bool playedCard) {
    if (heroes[i] == Widow) {
        // 红房子训练 II 也认「放置进场」。寡妇之怒的两张牌同时入场，抽牌统一在检索后处理。
        if (!ultimate && up(i, 6))
            draw(i, 1);
        if (phase == Defense && roller == i && pile[i].upgrades.size() == 3)
            ++defRolls;
        if (playedCard)
            flags[i]["upgrades"]++;
        if (playedCard && id == 19) {
            actor = phaseOwner();
            showToOpponent(1 - i, pile[1 - i].hand, "双棍突击 II · 展示手牌", {}, true);
        }
    }
    pile[i].upgrades.insert(id);
}
void Game::findUpgrade(int i, bool put, int n, Task done) {
    auto finish = [=] {
        auto &d = pile[i].deck;
        shuffle(d.begin(), d.end(), rng);
        if (done)
            done();
    };
    vector<Option> opts;
    for (int id : pile[i].deck)
        if (cardInfo(heroes[i], id).slot >= 0) {
            string title = cardInfo(heroes[i], id).name;
            opts.push_back({title, [=] {
                                auto take = [=] {
                                    auto &b = pile[i];
                                    b.deck.erase(find(b.deck.begin(), b.deck.end(), id));
                                    if (put) {
                                        install(i, id, false);
                                        note(p[i].name + " 检索 " + title);
                                    } else
                                        b.hand.push_back(id);
                                    if (n > 1)
                                        findUpgrade(i, put, n - 1, done);
                                    else
                                        finish();
                                };
                                if (put) take();
                                else showToOpponent(i, {id}, "隐蔽行动 · 展示升级牌", take);
                            }});
            opts.back().showCard(id, put ? "放置升级牌" : "展示并拿取");
        }
    if (opts.empty()) {
        finish();
        return;
    }
    if (ultimate)
        opts.push_back({"结束检索", finish});
    ask(i, "检索英雄升级牌", opts);
}
void Game::orderDeck(int i, Cards top, Task done) {
    if (top.empty()) {
        if (done)
            done();
        return;
    }
    vector<Option> opts;
    for (int k = 0; k < int(top.size()); k++) {
        int id = top[k];
        auto rest = top;
        rest.erase(rest.begin() + k);
        opts.push_back({cardInfo(heroes[i], id).name, [=] {
                            pile[i].deck.push_back(id);
                            orderDeck(i, rest, done);
                        }});
        opts.back().showCard(id, "放到牌顶");
    }
    ask(i, "重排牌顶 · 最后选择的牌在最上方", opts);
}
void Game::intel(int i, bool search) {
    auto &b = pile[i];
    Cards top, upgrades;
    bool found = false;
    for (int n = search ? 3 : 5; n > 0 && !b.deck.empty(); --n) {
        int id = b.deck.back();
        b.deck.pop_back();
        bool upgrade = cardInfo(heroes[i], id).slot >= 0;
        found |= upgrade;
        if (!search && upgrade)
            upgrades.push_back(id);
        else
            top.push_back(id);
    }
    if (!upgrades.empty()) {
        showToOpponent(i, upgrades, "诡诈 · 展示升级牌", [=] {
            auto &hand = pile[i].hand;
            hand.insert(hand.end(), upgrades.begin(), upgrades.end());
            orderDeck(i, top);
        });
    } else if (search && !found && !top.empty()) {
        // 选择标题会发给双方，牌面只在选择方的视图里预览。
        ask(i, "隐蔽行动 · 是否公开牌顶并检索？",
            {{"展示并检索",
              [=] {
                  showToOpponent(i, top, "隐蔽行动 · 展示牌顶", [=] {
                      auto &deck = pile[i].deck;
                      deck.insert(deck.end(), top.rbegin(), top.rend());
                      findUpgrade(i, false);
                  });
              }},
             {"不展示，重排牌顶", [=] { orderDeck(i, top); }}});
        pending.front().previewCards = top;
    } else
        orderDeck(i, top);
}
void Game::widowActions(int a) {
    if (active == a && (phase == Main || phase == After) && countStatus(a, "covert") && !flags[a]["intel"]) {
        auto pay = [=] {
            flags[a]["intel"] = 1;
            p[a].lostStatus("covert", 1);
        };
        offerCost("covert", 1, "隐蔽行动 · 查看顶三张", [=] {
            pay();
            intel(a, true);
        });
        for (int id : pile[a].hand)
            if (cardInfo(heroes[a], id).slot >= 0)
                offerCost("covert", 1, "隐蔽行动 · 放置 " + cardInfo(heroes[a], id).name, [=] {
                    pay();
                    auto &b = pile[a];
                    b.hand.erase(find(b.hand.begin(), b.hand.end(), id));
                    install(a, id, false);
                }).showCard(id, "放置升级牌");
    }
    if (phase == Final && countStatus(a, "agile") && exchange.incoming[a].preventable())
        offerCost("agile", 1, "敏捷 · 1–3 防止一半", [=] {
            p[a].lostStatus("agile", 1);
            rollFor(a, 1, "敏捷", [=](Cards v) {
                flags[a]["agileRoll"] = v[0];
                if (v[0] <= 3)
                    exchange.incoming[a].halve("敏捷");
            });
        });
}
void Game::widowMoves(vector<Strings> &out) {
    int a = active, e = 0, b = 0, s = 0;
    for (int f : natural()) {
        e += f <= 2;
        b += f >= 3 && f <= 5;
        s += f == 6;
    }
    auto mv = [&](int k, int sub = 0, string label = "") {
        out.push_back({"slot" + to_string(k), to_string(sub), label.empty() ? kits[Widow].names[k] : label});
    };
    if (b >= 3)
        mv(0, b);
    if (e >= 3 && b >= 2)
        mv(1);
    if (e >= 2 && b && s)
        mv(2);
    if (straight() >= 4)
        mv(3);
    if (straight() == 5)
        mv(4);
    if (s >= 4)
        mv(5);
    if (s == 5)
        mv(8);
    if (up(a, 2) && e >= 2 && b && s >= 2)
        mv(2, 1, "间谍游戏");
    if (up(a, 1) && e >= 2 && b >= 2)
        mv(1, 1, "隐秘任务");
    if (up(a, 4) && e && b >= 3)
        mv(4, 1, "颠覆");
    if (up(a, 5) && s >= 3)
        mv(5, 1, "侦察");
}
void Game::widowSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k), n = pile[a].upgrades.size();
    if (sub == 1) {
        if (k == 1)
            bomb(a);
        else
            add(a, "agile");
        if (k == 2 || k == 4)
            add(a, "covert");
        if (k == 2)
            startAttack(6, Kind::Undefendable);
        else {
            stage(After, a);
            if (k == 5)
                findUpgrade(a, true);
        }
        return;
    }
    switch (k) {
    case 0:
        startAttack(2 + sub + u);
        break;
    case 1:
        p[a].addCP(1);
        startAttack(6 + u + n);
        break;
    case 2:
        add(a, "agile");
        if (u)
            bomb(a);
        tickBombs(1 - a);
        afterDamage([=] {
            tickBombs(a);
            afterDamage([=] {
                if (!u)
                    bomb(a);
                stage(After, a);
            });
        });
        break;
    case 3:
        bomb(a);
        startAttack(5 + u + 2 * (n >= 3));
        break;
    case 4:
        add(a, "agile");
        rollFor(a, 4 + u, [=](Cards v) {
            int b = 0, s = 0;
            for (int f : v) {
                b += f >= 3 && f <= 5;
                s += f == 6;
            }
            if (s + b < int(v.size()))
                bomb(a);
            if (s >= 2)
                add(a, "covert");
            startAttack(7 + b);
        });
        break;
    case 5:
        add(a, "agile");
        if (u || n >= 2)
            p[a].addCP(1);
        startAttack(6 + u + n, Kind::Undefendable);
        break;
    case 8: {
        bool trained = up(a, 6);
        ultimate = true;
        findUpgrade(a, true, 2, [=] {
            if (trained)
                draw(a, int(pile[a].upgrades.size()) - n);
            bomb(a);
            startAttack(10, Kind::Ultimate);
        });
        break;
    }
    }
}
void Game::widowDefense(int d) {
    int e = 0, s = 0;
    for (int f : natural()) {
        e += f <= 2;
        s += f == 6;
    }
    counter(d, int(faces.size()) - s - e);
    exchange.incoming[d].block(e, "防御骰");
    if (s >= 2)
        bomb(d);
}
void Game::widowCard(int a, int id, bool options, vector<Move> &out, Move) {
    if (options) {
        bool main = a == active && (phase == Main || phase == After);
        if ((main && (id == 27 || id == 28 || id == 33)) || id == 32 ||
            (phase == Final && exchange.incoming[a].preventable() &&
             ((id == 31 && exchange.incoming[a].attack) || (id == 29 && flags[a]["agileRoll"] >= 5))) ||
            (id == 30 && a == active && (phase == Attack || phase == Final)))
            out.push_back({id, "打出"});
        return;
    }
    if (id == 27)
        intel(a, false);
    if (id == 28) {
        bomb(a);
        if (pile[a].upgrades.size() >= 4)
            add(a, "agile");
    }
    if (id == 29)
        exchange.incoming[a].cancel(cardInfo(heroes[a], id).name);
    if (id == 30)
        exchange.incoming[1 - a].modify(2 + flags[a]["upgrades"], cardInfo(heroes[a], id).name);
    if (id == 31)
        rollFor(a, 2, cardInfo(heroes[a], id).name, [=](Cards v) {
            if (v[0] <= 2 || v[1] <= 2)
                p[a].addCP(1);
            if (v[0] == 6 || v[1] == 6)
                exchange.incoming[a].halve(cardInfo(Widow, id).name);
        });
    if (id == 32)
        add(a, "agile", 2);
    if (id == 33)
        rollFor(a, 1, cardInfo(heroes[a], id).name, [=](Cards v) {
            if (v[0] == 6) {
                add(a, "covert");
                bomb(a);
            } else
                draw(a, 1);
        });
}
