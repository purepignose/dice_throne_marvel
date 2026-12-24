#pragma once
#include "battlestate.h"
#include <array>

enum class Kind { Normal, Undefendable, Pure, Collateral, Ultimate };
inline const std::string kindName[] = {"普通", "不可防御", "真实", "附属", "终极"};
struct Hit {
    int amount = 0;
    Kind kind = Kind::Normal;
    bool attack = true;
    bool canDefend() const { return attack && amount > 0 && kind == Kind::Normal; }
    bool preventable() const { return amount > 0 && kind != Kind::Ultimate; }
    void modify(int delta);
    void prevent(int points);
};
struct Exchange {
    // 每个下标存放该玩家即将承受的伤害
    Hit incoming[2];
    int healing[2]{};
    void apply(std::array<BattleState, 2> &players) const;
};
