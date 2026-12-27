#include "../core/game.h"
namespace {
string abilityKey(const Strings &m) {
    if (m[0].rfind("slot", 0) == 0 && m[1] == "1" && m.size() > 2)
        return m[0] + "." + m[2];
    return m[0];
}
} // namespace
vector<Strings> Game::matches() {
    auto out = rawMatches();
    auto &ban = seals[active];
    out.erase(remove_if(out.begin(), out.end(), [&](auto &m) { return ban.count(abilityKey(m)); }),
              out.end());
    return out;
}
void Game::clearSeal(int i) {
    seals[i].clear();
    p[i].setStatus("seal", 0);
}
void Game::seal(int a, int n) {
    int i = 1 - a;
    if (!n || seals[i].size() >= 3)
        return;
    // 仅枚举 252 个无序骰池，沿用实际匹配逻辑，包括升级后新增的能力。
    int original = active, foreign = foreignDie;
    Cards saved = faces;
    active = i;
    foreignDie = -1;
    map<string, string> names;
    faces.resize(5);
    function<void(int, int)> enumerate = [&](int k, int low) {
        if (k == 5) {
            for (auto &m : matches()) {
                if (m[0] == "slot8" || m[0] == "wakanda_forever")
                    continue;
                string title = m.size() > 2 ? m[2] : "豹之反应";
                if (heroes[i] == Panther) {
                    for (auto &sk : hero.sd)
                        if (sk.id == m[0])
                            title = sk.name;
                }
                names[abilityKey(m)] = title.substr(0, title.find(" · "));
            }
            return;
        }
        for (int f = low; f <= 6; f++) {
            faces[k] = f;
            enumerate(k + 1, f);
        }
    };
    enumerate(0, 1);
    faces = saved;
    active = original;
    foreignDie = foreign;
    if (names.size() <= 1)
        return;
    vector<Option> opts;
    for (auto &[key, title] : names)
        opts.push_back({title, [=, id = key, label = title] {
                            seals[i][id] = label;
                            add(i, "seal");
                            note("封印 " + label);
                            seal(a, n - 1);
                        }, i, key});
    ask(a, "封印 · 选择敌方进攻能力", opts);
}
void Game::illusion(int a) {
    p[a].lostStatus("illusion", 1);
    vector<Option> arrange;
    Cards order = {0, 1, 2};
    string names[] = {"半防", "零防", "全防"};
    do {
        string title = names[order[0]] + "  /  " + names[order[1]] + "  /  " + names[order[2]];
        arrange.push_back(
            {title, [=] {
                 vector<Option> suggest;
                 for (int hint = 0; hint <= 3; hint++)
                     suggest.push_back(
                         {hint ? "推荐位置 " + to_string(hint) : "不推荐位置", [=] {
                              auto reveal = [=](int k) {
                                  auto &hit = exchange.incoming[a];
                                  illusionResult = order[k];
                                  illusionIndex = k;
                                  if (illusionResult == 0)
                                      hit.halve("幻象");
                                  if (illusionResult == 1)
                                      trick(1 - a, 1, a);
                                  if (illusionResult == 2) {
                                      hit.cancel("幻象");
                                      flags[a]["illusionDone"] = 1;
                                  }
                                  note("幻象揭晓 · " + string(illusionResult == 0   ? "防止一半"
                                                              : illusionResult == 1 ? "攻击者获得诡计多端"
                                                                                    : "防止全部"));
                                  ask(1 - a, "幻象揭晓", {{"继续结算", [] {}}});
                              };
                              vector<Option> picks;
                              for (int k = 0; k < 3; k++)
                                  picks.push_back({"翻开第 " + to_string(k + 1) + " 张", [=] { reveal(k); }});
                              picks.push_back(
                                  {"随机翻一张", [=] { reveal(uniform_int_distribution<int>(0, 2)(rng)); }});
                              ask(1 - a,
                                  hint ? "选择幻象 · 对方推荐第 " + to_string(hint) + " 张"
                                       : "选择幻象 · 翻开一张",
                                  picks);
                          }});
                 ask(a, "幻象 · 是否推荐位置？", suggest);
             }});
    } while (next_permutation(order.begin(), order.end()));
    ask(a, "幻象 · 从左至右安排牌序", arrange);
}
void Game::trick(int i, int amount, int source) {
    while (amount-- > 0 && countStatus(i, "trick") < 2) {
        p[i].gotStatus("trick", 1);
        trickOwners[i].push_back(source);
    }
}
void Game::distribute(int a, int n, bool optional) {
    if (!n)
        return;
    vector<Option> opts;
    for (int i : {a, 1 - a})
        if (countStatus(i, "trick") < 2)
            opts.push_back({"给予 " + p[i].name, [=] {
                                trick(i, 1, a);
                                distribute(a, n - 1, optional);
                            }});
    if (optional && !opts.empty())
        opts.push_back({"完成分配", [] {}});
    ask(a, "诡计多端 · 剩余 " + to_string(n), opts);
}
void Game::trickChoice(int owner, int target, int power, Task done) {
    ask(owner, "诡计多端 · 为" + p[target].name + "选择",
        {{"治疗 " + to_string(power),
          [=] {
              p[target].healHP(power);
              done();
          }},
         {"获得 3 CP",
          [=] {
              p[target].addCP(3);
              done();
          }},
         {"受到 " + to_string(power) + " 伤害", [=] { independent(target, power, done); }}});
}
void Game::trickRoll(int i, int change) {
    if (phase == Over)
        return;
    if (!countStatus(i, "trick")) {
        upkeepDelta[i] += change;
        continueMaintenance(i);
        return;
    }
    // 镜像局由持有者确定逐枚结算顺序，掷出 2–5 后由该枚标记的原主人选择。
    set<int> sources(trickOwners[i].begin(), trickOwners[i].end());
    if (sources.empty())
        sources.insert(heroes[i] == Loki ? i : 1 - i);
    vector<Option> opts;
    for (int owner : sources) {
        string title = sources.size() == 1 ? "移除一枚并掷骰" : "掷骰 · 来自" + p[owner].name;
        opts.push_back({title, [=] {
                            auto &queue = trickOwners[i];
                            auto it = find(queue.begin(), queue.end(), owner);
                            if (it != queue.end())
                                queue.erase(it);
                            p[i].lostStatus("trick", 1);
                            rollFor(i, 1, "诡计多端", [=](Cards v) {
                                if (v[0] == 1 || v[0] == 6) {
                                    if (v[0] == 1)
                                        p[i].cp = max(0, p[i].cp - 1);
                                    else
                                        p[i].addCP(2);
                                    trickRoll(i, change);
                                    return;
                                }
                                ask(owner, "诡计多端 · 为" + p[i].name + "选择",
                                    {{"治疗 2", [=] { trickRoll(i, change + 2); }},
                                     {"获得 1 CP",
                                      [=] {
                                          p[i].addCP(1);
                                          trickRoll(i, change);
                                      }},
                                     {"受到 2 伤害", [=] { trickRoll(i, change - 2); }}});
                            });
                        }});
    }
    ask(i, "维护 · 诡计多端", opts);
}
