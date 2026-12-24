#pragma once
#include "combat.h"
#include "listener.h"
#include "../hero/black_panther.h"
#include <deque>
#include <set>
#include <random>

using Cards = std::vector<int>;
inline const std::string energy = "kinetic_energy", suit = "vibranium_suit";
inline const std::string cardName[] = {"",
                                       "乾坤大挪移",
                                       "状什么态",
                                       "一掷千金",
                                       "起开",
                                       "超级加倍",
                                       "加倍",
                                       "拜拜了您内",
                                       "弹一手",
                                       "老板大气",
                                       "下次一定",
                                       "意不意外",
                                       "不愧是我",
                                       "惊不惊喜",
                                       "俺也一样",
                                       "我又行了",
                                       "抬一手",
                                       "就这",
                                       "玩得六啊",
                                       "振金爪击 II",
                                       "心形草 II",
                                       "隐形突袭 II",
                                       "流星一击 II",
                                       "多面手 II",
                                       "先祖之力 II",
                                       "能量吸收 II",
                                       "巴申卡的荣耀 II",
                                       "不顾一切",
                                       "重振旗鼓",
                                       "瓦坎达的勇士",
                                       "坚定不移",
                                       "共振",
                                       "坚守",
                                       "巴斯特的护佑"};
inline constexpr int cost[] = {0, 2, 2, 0, 1, 2, 1, 2, 1, 0, 1, 3, 1, 2, 1, 1, 1,
                               0, 1, 1, 2, 1, 2, 2, 2, 0, 2, 0, 0, 2, 1, 1, 0, 0};
enum Phase { Main, Roll, Declare, Extra, Attack, Defense, Final, After, Discard, Over };
inline const std::string phaseName[] = {"主要阶段 I", "进攻投掷", "技能响应",    "多面手",   "攻击修正",
                                        "防御投掷",   "伤害结算", "主要阶段 II", "弃牌阶段", "对局结束"};
struct Pile {
    Cards deck, hand, discarded;
    std::set<int> upgrades;
    bool has(int id) const { return upgrades.count(id); }
};
struct Move {
    int group; // 0 通用，-1 重投掩码，-2 技能，正数为卡牌编号
    std::string text;
    int x = 0, y = 0;
};
struct Game {
    HeroData hero;
    std::array<BattleState, 2> p;
    Pile pile[2];
    std::mt19937 rng{std::random_device{}()};
    int active = 0, actor = 0, turn = 1, rolls = 0, roller = 0, passes = 0;
    Phase phase = Main;
    Cards faces, savedDice;
    // 仅描述本次公开动作，动画不参与结算。
    int spinning = 0, played = 0, held = 0;
    int stopped = 0, resumeActor = 0;
    bool perform(int who, int index, int mask);
    std::string declared, announcedSkill;
    bool activated = false;
    int rollingCard = 0, savedRoller = 0;
    void finishCardRoll();
    std::string skill, result;
    int burstDamage = 5, sub = 0, extraCard = 0, firstDie = -1, defRolls = 0;
    bool changed = false, ultimate = false;
    Exchange exchange;
    std::deque<int> bursts;
    std::deque<std::string> log;
    Game();
    void note(std::string text);
    void draw(int who, int n);
    void gain(int who, int n);
    void armor(int who);
    void stage(Phase next, int who);
    void nextTurn();
    void selectskill();
    void startAttack(int amount, Kind kind = Kind::Normal);
    void resolve();
    bool finished();
    void advance();
    std::vector<Strings> matches();
    std::vector<Move> moves();
    void cardMoves(std::vector<Move> &out, int id);
    void play(Move m);
    void edit(int id, int x, int y);
    bool act(int who, int index, int mask = 0);
    json view(int who);
};
