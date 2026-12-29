#include "strategy.inc"
// Two independent SFML windows. Drive only UI inputs, never Game::act or Link::move.
using namespace std;
int main(int argc, char **argv) try {
    if (argc != 4)
        return 2;
    int seat = stoi(argv[1]), hero = stoi(argv[2]);
    string key = string("check-live-") + argv[3] + "-" + argv[1];
    ofstream log(key + ".log"), trace(key + ".jsonl");
    sf::RenderWindow win(sf::VideoMode(800, 500), seat ? "Panther / Guest" : "Panther / Host",
                         sf::Style::Titlebar | sf::Style::Close);
    win.setPosition({seat ? 820 : 0, 70});
    win.setView(sf::View(sf::FloatRect(0, 0, 1440, 900)));
    Link l;
    UI u(win, l);
    sf::Clock timer, idle;
    auto frame = [&](int x = -1, int y = -1) {
        u.clicked = x >= 0;
        u.mouse = {float(x), float(y)};
        u.frame();
        win.display();
    };
    auto shot = [&](string name) {
        sf::Texture t;
        t.create(800, 500);
        t.update(win);
        t.copyToImage().saveToFile(key + "-" + name + ".png");
    };
    frame();
    if (seat)
        frame(460, 593);
    else
        frame(311, 432);
    int last = -1, clicks = 0, seen = 0, attempts = 0, lastReply = -1;
    set<string> images;
    while (idle.getElapsedTime().asSeconds() < 30 && timer.getElapsedTime().asSeconds() < 540) {
        sf::Event e;
        while (win.pollEvent(e))
            if (e.type == sf::Event::Closed)
                return 3;
        l.poll();
        if (!l.error.empty()) {
            log << l.error << endl;
            return 4;
        }
        auto &j = l.state;
        if (j.is_null() || l.pending) {
            sf::sleep(sf::milliseconds(3));
            continue;
        }
        if (int(l.rev) != last) {
            idle.restart();
            last = l.rev;
            attempts = 0;
            frame();
            if (!l.selecting()) {
                json pub = j;
                for (auto field : {"hand", "moves", "me", "intel", "extra", "cardBlocks"})
                    pub.erase(field);
                trace << last << " " << pub.dump() << endl;
                ++seen;
                if (j["reply"] != "" && lastReply != last) {
                    log << last << " priority " << j["reply"] << " actor=" << j["actor"] << endl;
                    lastReply = last;
                    if (images.insert("reply").second)
                        shot("reply");
                }
                if (j["illusion"] != -1 && images.insert("illusion").second)
                    shot("illusion");
                if (j["phase"] == Over) {
                    shot("end");
                    log << "END " << j["turn"] << " " << j["result"] << " " << j["players"][0]["hp"] << " "
                        << j["players"][1]["hp"] << " snapshots=" << seen << " clicks=" << clicks << endl;
                    sf::sleep(sf::milliseconds(700));
                    return 0;
                }
            }
        }
        if (l.selecting()) {
            if (!j["locked"][seat].get<bool>()) {
                if (j["cursor"][seat] != hero)
                    frame(148 + 160 * hero, 650);
                else
                    frame(720, 840);
            } else
                sf::sleep(sf::milliseconds(5));
            continue;
        }
        if (j["actor"] != seat) {
            sf::sleep(sf::milliseconds(4));
            continue;
        }
        if (u.timeline.getElapsedTime().asSeconds() < u.stopAt) {
            frame();
            continue;
        }
        auto &m = j["moves"];
        int best=choosePlay(j,hero);
        if (best < 0) {
            log << "empty" << endl;
            break;
        }
        auto &choice = m[best];
        int g = choice[0], x = 0, y = 0, k = 0;
        for (int i = 0; i < best; i++)
            if (m[i][0] == g)
                k++;
        string title = j["question"];
        if (g == -5) {
            x = 1100;
            y = 580;
        } else if (g == 0) {
            x = u.info == 13 ? 865 : 1270;
            y = u.info == 13 ? 522 : 594;
        } else if (g == -4) {
            x = 810;
            y = 752;
        } else if (g == -1 || g == -3) {
            x = 990;
            y = 594;
        } else if (g == -2) {
            x = 952 + 173 * (k % 3);
            y = 436 + 45 * (k / 3);
        } else if (g == -6 || g == -7) {
            int choices = 0;
            Cards ids;
            map<string,int> groups;
            for (int i = 0; i < int(m.size()); ++i) {
                if (m[i][0] != -6 && m[i][0] != -7) continue;
                int row = choices;
                if (m[i].size() > 4 && m[i][4].contains("targetFace")) {
                    auto result = groups.emplace(UI::dieEditSource(m[i]), row);
                    row = result.first->second;
                    if (result.second) ++choices;
                } else ++choices;
                if (choices > int(ids.size())) ids.push_back(i);
                if (i == best) k = row;
            }
            if (u.info == 11 && !groups.empty()) frame();
            if (u.info != 11) {
                x = 425;
                y = 515;
            } else if (j.contains("reveal")) {
                x = 720;
                y = 766;
            } else if (g == -7 && choice.size() > 4 && choice[4].contains("diceMask")) {
                int n = j["effectDice"].size(), bits = choice[4]["diceMask"];
                for (int i = 0; i < n; ++i)
                    if (bits & (1 << i)) frame(720 + (2*i-n+1)*(n > 3 ? 195 : 213)/2, 448);
                x = 992;
                y = 620;
            } else if (!u.diceSource.empty() && choice.size() > 4 && choice[4].contains("targetFace")) {
                if (u.diceSource != UI::dieEditSource(choice))
                    frame(UI::dieEditSource(choice) == "prob" ? 420 : 670, 213);
                int bits = choice[4]["diceMask"], n = j["dice"].size(), count = 0, pos = 0;
                for (int i = 0; i < n; ++i)
                    if (bits & (1 << i)) frame(720 + (2*i-n+1)*153/2, 358);
                for (int i = 0; i < int(m.size()); ++i) {
                    if (m[i].size() < 5 || !m[i][4].contains("targetFace") ||
                        UI::dieEditSource(m[i]) != u.diceSource || m[i][4]["diceMask"] != bits) continue;
                    if (i == best) pos = count;
                    ++count;
                }
                if (count > 1) frame(720 + (2*pos-count+1)*68, 543);
                x = 992;
                y = 688;
            } else if (auto menu = u.cardMenu(ids); !menu.tiles.empty()) {
                auto center = [&](sf::FloatRect r) {
                    x = int(r.left + r.width / 2);
                    y = int(r.top + r.height / 2);
                };
                int target = ids[k];
                for (int t = 0; t < int(menu.tiles.size()); ++t) {
                    const auto &options = menu.tiles[t].moves;
                    auto it = find(options.begin(), options.end(), target);
                    if (it == options.end()) continue;
                    if (u.page != t / 10) {
                        x = u.page < t / 10 ? 867 : 737;
                        y = 148;
                    } else if (u.pickedCard != t) center(menu.tileRect(t));
                    else center(UI::CardMenu::confirmRect(it - options.begin(), options.size()));
                }
                for (int i = 0; i < int(menu.other.size()); ++i) {
                    if (menu.other[i] != target) continue;
                    if (u.otherPage == i / 3) center(menu.otherRect(i));
                    else {
                        x = u.otherPage < i / 3 ? 868 : 200;
                        y = 666;
                    }
                }
            } else if (u.hasSealPanel()) {
                x = 400 + 282 * (k % 2);
                y = 275 + 70 * (k / 2);
            } else if (title.find("幻象 · 从左") == 0) {
                int order[] = {0, 1, 2};
                for (int i = 0; i < k; i++)
                    next_permutation(order, order + 3);
                for (int i = 0; i < 2; i++) {
                    if (u.illusionOrder[i] == order[i])
                        continue;
                    int target = find(u.illusionOrder, u.illusionOrder + 3, order[i]) - u.illusionOrder;
                    frame(428 + 292 * i, 400);
                    u.drop = {428.f + 292 * target, 400};
                    u.released = true;
                    frame();
                }
                x = 720;
                y = 730;
            } else if (title.find("幻象 · 是否推荐") == 0) {
                if (k)
                    frame(428 + 292 * (k - 1), 400);
                x = 720;
                y = 730;
            } else if (title.find("选择幻象") == 0) {
                x = k == 3 ? 720 : 420 + 293 * k;
                y = k == 3 ? 744 : 680;
            } else if (j["illusion"] != -1) {
                x = 720;
                y = 690;
            } else {
                x = 400 + 466 * (k % 2);
                y = 260 + u.choiceShift(choices) + 74 * (k / 2);
            }
        } else {
            if (!u.selected) {
                auto hand = j["hand"].get<Cards>();
                int pos = find(hand.begin(), hand.end(), g) - hand.begin();
                if (pos / 10 != u.handPage) {
                    x = pos / 10 > u.handPage ? 138 : 50;
                    y = 837;
                } else {
                    x = UI::handX(pos, int(hand.size())) + 58;
                    y = 760;
                }
            } else if (editsDie(hero, g) && choice[2] != -1) {
                if (u.chosenDie < 0) {
                    x = 730 + 126 * choice[2].get<int>();
                    y = 360;
                } else if (g == 12 || g == 16) {
                    x = 825;
                    y = 587;
                } else if (u.preview < 0) {
                    x = 726;
                    y = 610;
                } else {
                    x = 1100;
                    y = 758;
                }
            } else {
                bool split = j["phase"] != Discard || any_of(m.begin(), m.end(), [&](const json &opt) {
                    return opt[0] == g && opt[2] != -1;
                });
                if (choice[2] == -1 && split) {
                    x = 1060;
                    y = 792;
                } else {
                    if (split && k && m[best - k][2] == -1)
                        --k;
                    x = 775 + 260 * (k % 2);
                    y = 265 + (k / 2) * 70;
                }
            }
        }
        log << last << " " << j["turn"] << " " << j["phase"] << " " << title << " " << choice << " " << x
            << "," << y << " info=" << u.info << endl;
        if (++attempts > 8)
            break;
        ++clicks;
        frame(x, y);
    }
    shot("blocked");
    log << "BLOCKED " << last << " " << l.state.dump() << endl;
    return 5;
} catch (const exception &ex) {
    cerr << ex.what() << endl;
    return 6;
}
