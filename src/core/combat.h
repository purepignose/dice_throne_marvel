#pragma once
#include "battlestate.h"
#include <algorithm>
#include <array>
#include <functional>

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
    // Record sources before settle() folds the hit into its final amount.
    int base = -1;
    std::string modifiers, shields, halfSources, fullSource;
    // 只有按当前驭电数计伤的攻击才启用，保留其他增伤和防护。
    int boltBonus = -1;
    int targetBonus = 0, reflected = 0, redirected = 0;
    bool shadowed = false; // Reversible until damage resolves. A spent shield is tracked separately.
    void syncTarget(bool targeted) {
        int extra = targeted && attack && amount > 0 && kind != Kind::Pure && kind != Kind::Collateral ? 2 : 0;
        amount += extra - targetBonus;
        targetBonus = extra;
    }
    void syncBolts(int count) {
        if (boltBonus < 0) return;
        amount += count - boltBonus;
        boltBonus = count;
    }
    void halve(const std::string &source) {
        ++halves;
        halfSources += "   " + source + "减半";
    }
    void cancel(const std::string &source) {
        all = true;
        fullSource = source;
    }
    void block(int n, const std::string &source) {
        blocked += n;
        if (n > 0) shields += "   " + source + " −" + std::to_string(n);
    }
    std::string breakdown(int hpBefore) const {
        std::string line = "基础 " + std::to_string(base < 0 ? amount : base);
        if (boltBonus > 0) line += "   驭电 +" + std::to_string(boltBonus);
        if (reflected) line += "   弹反 +" + std::to_string(reflected);
        if (targetBonus) line += "   锁定 +2";
        line += modifiers + shields;
        if (blocked && shields.empty()) line += "   抵挡 −" + std::to_string(blocked);
        if (shadowed) line += "   暗影免伤";
        else if (all) line += "   " + fullSource + "全部抵挡";
        else if (!halfSources.empty()) line += halfSources;
        else if (halves) line += "   减半 ×" + std::to_string(halves);
        if (redirected) line += "   妮拉承担 "+std::to_string(redirected);
        if (survivor) line += "   不屈的意志";
        return line + "   →   " + std::to_string(total(hpBefore)) + " 点";
    }
    int total(int hpBefore = -1) const {
        int sub = std::max(0, amount - blocked);
        int damage = (all || shadowed) ? 0 : std::max(0, sub - halves * ((sub + 1) / 2));
        damage=std::max(0,damage-redirected);
        return survivor ? std::min(damage, std::max(0, (hpBefore < 0 ? survivor->hp : hpBefore) - 1)) : damage;
    }
    void settle() {
        amount = total();
        halves = blocked = redirected = 0;
        all = shadowed = false;
        survivor = nullptr;
    }
    bool canDefend() const { return attack && amount > 0 && kind == Kind::Normal; }
    bool preventable() const { return amount > 0 && kind != Kind::Ultimate; }
    void modify(int delta, const std::string &source = "攻击修正");
    void prevent(int points);
};
struct Exchange {
    // 每个下标存放该玩家即将承受的伤害
    Hit incoming[2];
    int healing[2]{}, steal[2]{};
    // 与本次攻击同时结算的附属伤害，不受锁定、攻击修正或防御能力影响。
    int collateral[2]{};
    // 牌面写在攻击伤害“然后”之后的奖励，须等本次攻击和防御全部结算。
    std::function<void()> reward;
    void apply(std::array<BattleState, 2> &players) const;
};
