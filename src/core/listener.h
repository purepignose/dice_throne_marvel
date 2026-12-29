#pragma once
#include <string>
#include<vector>
#include "dice.h"

class BattleState;

struct Event{
    std::string type;
    bool cancelled = false;
    virtual ~Event() = default;
};

struct DealDamage : Event {
    // 预结算时仅修改数值，双方确认后才真正扣血。
    bool preview = false;
    bool attack = true;
    BattleState* source;
    BattleState* target;
    int amount;
    std::string damageType;
    DealDamage(BattleState* s, BattleState* t, int a, std::string dt)
        : source(s), target(t), amount(a), damageType(dt) { type = "DealDamage"; }
};

struct GainStatus : Event {
    BattleState* target;
    std::string statusId;
    int amount;
    GainStatus(BattleState* t, std::string id, int a)
        : target(t), statusId(id), amount(a) { type = "GainStatus"; }
};

struct LoseStatus : Event {
    BattleState* target;
    std::string statusId;
    int amount;
    LoseStatus(BattleState* t, std::string id, int a)
        : target(t), statusId(id), amount(a) { type = "LoseStatus"; }
};

struct HealHP : Event {
    BattleState* target;
    int amount;
    HealHP(BattleState* t, int a) : target(t), amount(a) { type = "HealHP"; }
};

struct GainCP : Event {
    BattleState* target;
    int amount;
    GainCP(BattleState* t, int a) : target(t), amount(a) { type = "GainCP"; }
};

struct SpendCP : Event {
    BattleState* target;
    int amount;
    SpendCP(BattleState* t, int a) : target(t), amount(a) { type = "SpendCP"; }
};

struct RollEvent : Event {
    BattleState* who;
    std::vector<int> results;    // 骰子结果，监听器可以改这个数组
    RollEvent(BattleState* w, int count, std::mt19937 &rng) : who(w), results(dice(count, rng)) {
        type = "Roll";
    }
};

class Listener{
    public:
        virtual ~Listener() = default;
        virtual void on(Event* e) = 0;

};


void fireEvent(Event* e ,bool takeOwnership = true);    //takeOwnerShip是判断是否要返回数值,true是不需要，false目前只有投骰子
void registListener(Listener* l);
void initListeners();


