#pragma once
#include "combat.h"
#include "listener.h"
#include "../hero/black_panther.h"
#include <deque>
#include <functional>
#include <map>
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
                               0, 1, 1, 2, 1, 2, 2, 2, 0, 2, 0, 1, 2, 1, 1, 0, 0};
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
enum FighterId { Thor, Widow, Doctor, Miles, Panther, Witch, Captain, Loki };
inline const std::string folder[] = {"thor",          "black_widow",   "doctor_strange", "miles_morales",
                                     "black_panther", "scarlet_witch", "captain_marvel", "loki"};
inline const std::string heroName[] = {"雷神", "黑寡妇",   "奇异博士", "蜘蛛侠",
                                       "黑豹", "绯红女巫", "惊奇队长", "洛基"};
inline bool editsDie(int h, int id) {
    return id == 8 || id == 11 || id == 12 || id == 13 || id == 14 || id == 16 || id == 18 ||
           (h == Witch && id >= 30 && id <= 32) || (h == Thor && id == 28);
}
struct CardDef {
    std::string name;
    int cp;
    int slot = -1;
};
struct Kit {
    std::vector<CardDef> cards;
    Strings names;
    int defense = 3;
};
inline Kit kits[8];
inline bool playable(int h) { return h >= 0 && h < 8 && (h == Panther || !kits[h].cards.empty()); }
inline CardDef cardInfo(int h, int id) {
    if (id <= 18 || h == Panther)
        return {cardName[id], cost[id], id >= 19 && id <= 26 ? id - 19 : -1};
    return kits[h].cards.at(id - 19);
}
inline int upgradeId(int h, int slot) {
    if (h == Panther)
        return slot + 19;
    int id = 19;
    for (auto &c : kits[h].cards) {
        if (c.slot == slot)
            return id;
        id++;
    }
    return -1;
}
struct TokenDef {
    std::string name, desc;
    int hero, cap, icon;
    bool movable = true, removable = true;
};
inline std::map<std::string, TokenDef> tokens;
struct Game {
    using Task = std::function<void()>;
    struct Option {
        std::string first;
        Task second;
        int previewSeat = -1;
        std::string skill;
        std::string spend;
        int quantity = 0, card = 0, damage = -1, halves = 0, prevent = 0;
        // 按骰子位置标记合法选项，同点数的骰子仍能各自选中。
        int diceMask = 0, targetFace = 0;
        // 选择一张牌不一定是在打出它。只有 card 参与费用与效果预估。
        int cardFace = 0;
        std::string cardAction;
        void showCard(int id, std::string verb) {
            cardFace = id;
            cardAction = std::move(verb);
        }
    };
    struct Decision {
        int who;
        std::string title;
        std::vector<Option> options;
        Cards previewCards; // 只发给当前查看者。展示时按出示方的英雄读取牌面。
        int shownBy = -1;
    };
    std::deque<Decision> pending;
    std::vector<Option> actions;
    std::array<int, 2> heroes;
    int lastPlayer = 0;
    std::map<std::string, int> flags[2];
    bool up(int i, int slot) const {
        for (int id : pile[i].upgrades)
            if (cardInfo(heroes[i], id).slot == slot)
                return true;
        return false;
    }
    bool canUpgrade(int i, int id) const {
        int slot = cardInfo(heroes[i], id).slot;
        for (int old : pile[i].upgrades)
            if (old >= id && cardInfo(heroes[i], old).slot == slot)
                return false;
        return true;
    }
    // 被覆盖的升级仍在场上，面板和记录只展示每个技能最上方的牌。
    Cards visibleUpgrades(int i) const {
        Cards top;
        std::set<int> seen;
        const auto &stack = pile[i].upgrades;
        for (auto it = stack.rbegin(); it != stack.rend(); ++it)
            if (seen.insert(cardInfo(heroes[i], *it).slot).second)
                top.insert(top.begin(), *it);
        return top;
    }
    int countStatus(int i, std::string id) { return p[i].getStatus(id); }
    void add(int i, std::string id, int amount = 1);
    void ask(int who, std::string title, std::vector<Option> options);
    void showToOpponent(int owner, Cards cards, std::string title, Task next, bool hand = false);
    void rollFor(int i, int count, std::string name, std::function<void(Cards)> done);
    void rollFor(int i, int count, std::function<void(Cards)> done) {
        rollFor(i, count, announcedSkill, std::move(done));
    }
    void completeRoll();
    std::vector<Move> effectMoves();
    bool rollPhase() const { return !maintaining && phase >= Roll && phase <= Final; }
    bool diceOpen() const {
        return rollDone || (bursts.empty() && (phase == Roll || phase == Declare || phase == Extra || phase == Defense));
    }
    std::string effectName;
    bool effectReroll = false;
    void independent(int target, int damage, Task done = {});
    void afterDamage(Task done);
    std::deque<Task> continuations;
    bool protecting = false;
    int burstHalves = 0;
    int burstTotal() const { return std::max(0, burstDamage - burstHalves * ((burstDamage + 1) / 2)); }
    void hitNow(int target, int damage, int halves = 0);
    void protectSideHit(int target, int damage, int halves = 0);
    std::deque<std::pair<int, int>> sideHits;
    void maintain(int i);
    void specialActions(int a);
    void specialCard(int a, int id, bool options, std::vector<Move> &out, Move m = {});
    void heroMoves(std::vector<Strings> &out);
    void heroSkill();
    void defend(int d);
    int defenseCount(int i);
    int straight();
    void counter(int i, int n);
    void finalise();
    Option &offer(std::string name, Task run) {
        actions.push_back({std::move(name), std::move(run)});
        return actions.back();
    }
    Option &offerCost(std::string key, int n, std::string name, Task run) {
        auto &choice = offer(std::move(name), std::move(run));
        choice.spend = std::move(key);
        choice.quantity = n;
        return choice;
    }
    void cardOptions(int id, std::vector<Move> &out);
    bool canPlay(int i);
    std::function<void(Cards)> rollDone;
    struct RollSave {
        Cards faces;
        int roller, actor, passes;
    };
    RollSave beforeRoll;
    void resume();
    int restoreActor = -1;
    std::deque<int> beamTurns[2];
    void beam(int i, bool fresh);
    void captainMoves(std::vector<Strings> &out);
    void captainSkill();
    void captainDefense(int d);
    void captainActions(int a);
    void captainCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    bool away[2]{};
    // Public motion counters preserve a throw and recall resolved in the same update.
    int hammerMoves[2]{}, detonations[2]{}, spellCount[2]{}, lastSpell[2]{};
    void hammer(int a, int bonus = 0);
    void throwsOf(int a, int times, Task done);
    void odin(int a, bool retry);
    void thorMoves(std::vector<Strings> &out);
    void thorSkill();
    void thorDefense(int d);
    void thorActions(int a);
    void thorCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    void bomb(int a);
    void tickBombs(int i);
    void defuse(int i, int left1, int left2);
    void findUpgrade(int i, bool install, int n = 1, Task done = {});
    void orderDeck(int i, Cards top, Task done = {});
    void intel(int i, bool search);
    int revealedTo = -1;
    Cards revealedHand, effectDice;
    int effectRoller = 0;
    void install(int i, int id, bool playedCard);
    void widowMoves(std::vector<Strings> &out);
    void widowSkill();
    void widowDefense(int d);
    void widowActions(int a);
    void widowCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    void web(int a);
    void beginDefense(int d);
    void enterRoll();
    int defenseMode = 0;
    void milesMoves(std::vector<Strings> &out);
    void milesSkill();
    void milesDefense(int d);
    void milesActions(int a);
    void milesCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    int foreignDie = -1;
    Cards natural() const;
    void curseRoll(int a, int n, int bonus);
    void witchMoves(std::vector<Strings> &out);
    void witchSkill();
    void witchDefense(int d);
    void witchActions(int a);
    void witchCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    std::vector<Strings> rawMatches();
    std::map<std::string, std::string> seals[2];
    void seal(int a, int n);
    void clearSeal(int i);
    void illusion(int a);
    void trick(int i, int amount, int source);
    void distribute(int a, int n, bool optional = true);
    void trickRoll(int i, int change);
    void trickChoice(int owner, int target, int power, Task done);
    std::deque<int> trickOwners[2];
    int illusionResult = -1, illusionIndex = -1;
    void lokiMoves(std::vector<Strings> &out);
    void lokiSkill();
    void lokiDefense(int d);
    void lokiActions(int a);
    void lokiCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    Cards book[2];
    bool bound[2]{};
    int upkeepDelta[2]{};
    int sideBase = 0;
    Hit maintenanceHit[2];
    bool maintaining = false;
    Cards upkeepEffects;
    void continueMaintenance(int i);
    void finishMaintenance(int i);
    void protectUpkeep(int who, int damage, int halves, Task next);
    void beginBands(int i);
    void endBands();
    void targetHero(int a, std::string title, std::function<void(int)> apply);
    void prepare(int a, int id, Task done);
    void chooseSpell(int a, int zone, int left, Cards exclude, Task done, bool optional = true);
    void cast(int a, int id, bool discarded, Task done);
    void eye(int a, Cards top, int left);
    void foresight(int i, int count);
    void doctorMoves(std::vector<Strings> &out);
    void doctorSkill();
    void doctorDefense(int d);
    void doctorActions(int a);
    void doctorCard(int a, int id, bool options, std::vector<Move> &out, Move m);
    HeroData hero;
    std::array<BattleState, 2> p;
    Pile pile[2];
    std::mt19937 rng;
    int active = 0, actor = 0, turn = 1, rolls = 0, roller = 0, passes = 0;
    Phase phase = Main;
    Cards faces;
    Cards resolvingCards[2];
    // 仅描述本次公开动作，动画不参与结算。
    int spinning = 0, played = 0, held = 0;
    int stopped = 0, resumeActor = 0;
    // 响应期间保存的是玩家选定的目标和动作，结算时会重新验证其合法性。
    struct Reply {
        int owner, seat, savedPasses, turn;
        Phase phase;
        Move intent;
        std::string name;
        size_t burstCount;
    };
    std::vector<Reply> replies;
    int phaseOwner() const;
    bool inReply() const;
    bool offerReply(const Move &m);
    static bool isInstant(int h, int id);
    std::string cardBlock(int id);
    std::vector<Move> interrupts();
    void finishReply();
    bool perform(int who, int index, int mask, bool confirmed = false);
    void protectCardOptions(int target, int damage, int halves, int agileDie, std::vector<Option> &opts,
                            std::function<void(int, int, int)> again);
    void payProtection(int who, int id);
    void contestProtection(int t, std::string key, Task spend, Task retry);
    void protectSideHitImpl(int target, int damage, int halves, int agileDie);
    std::string declared, announcedSkill;
    bool activated = false;
    int rollingCard = 0;
    void finishCardRoll(int seat, int id, const Cards &results);
    std::string skill, result;
    int burstDamage = 5, sub = 0, extraCard = 0, firstDie = -1, defRolls = 0;
    bool changed = false, ultimate = false;
    Exchange exchange;
    std::deque<int> bursts;
    std::deque<std::string> log;
    std::deque<json> history;
    int eventNumber = 0;
    // Opening HP, followed by each completed turn. The terminal view adds the final turn.
    std::vector<std::array<int, 2>> hpByTurn;
    int sold = 0;
    json forecast(const Move &m);
    void reportHit(int seat, int hp, const Hit &hit, int healing, std::string type);
    Game(int left = Panther, int right = Panther, unsigned seed = std::random_device{}());
    // Pending callbacks refer to their owning match.
    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;
    void note(std::string text);
    void noteCard(std::string text, int seat, int id);
    void draw(int who, int n);
    void gain(int who, int n);
    void armor(int who);
    void stage(Phase next, int who);
    void nextTurn();
    void selectskill();
    void startAttack(int amount, Kind kind = Kind::Normal, bool charged = false);
    void resolve();
    bool finished();
    void advance();
    std::vector<Strings> matches();
    std::vector<Move> moves();
    bool canSell() const;
    void cardMoves(std::vector<Move> &out, int id);
    void play(Move m);
    void edit(int id, int x, int y, const std::string &source = {});
    bool act(int who, int index, int mask = 0);
    json view(int who);
};
