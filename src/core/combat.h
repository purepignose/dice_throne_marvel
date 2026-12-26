#pragma once
#include "battlestate.h"
#include <algorithm>
#include <array>

enum class Kind { Normal, Undefendable, Pure, Collateral, Ultimate };
inline const std::string kindName[] = {"普通", "不可防御", "真实", "附属", "终极"};
struct Hit {
    int amount = 0;
    Kind kind = Kind::Normal;
    bool attack = true;
    int halves = 0, blocked = 0;
    bool all = false;
    // 不屈的意志只保护本次攻击。独立伤害仍可能在结算前改变受击者的生命值。
    const BattleState *survivor = nullptr;
    int total() const {
        int sub = std::max(0, amount - blocked);
        int damage = all ? 0 : std::max(0, sub - halves * ((sub + 1) / 2));
        return survivor ? std::min(damage, std::max(0, survivor->hp - 1)) : damage;
    }
    void settle() {
        amount = total();
        halves = blocked = 0;
        all = false;
        survivor = nullptr;
    }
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
