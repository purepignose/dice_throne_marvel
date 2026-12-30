#include "combat.h"
#include "listener.h"
#include <algorithm>

void Hit::modify(int delta, const std::string &source) {
    if (!attack || kind == Kind::Pure || kind == Kind::Collateral)
        return;
    if (kind == Kind::Ultimate && delta < 0)
        return;
    if (base < 0) base = amount;
    int old = amount;
    amount = std::max(0, amount + delta);
    if (old != amount)
        modifiers += "   " + source + (delta > 0 ? " +" : " ") + std::to_string(amount - old);
}
void Hit::prevent(int points) {
    if (preventable())
        amount = std::max(0, amount - points);
}
void Exchange::apply(std::array<BattleState, 2> &players) const {
    for (int i = 0; i < 2; ++i) {
        int loss = incoming[i].amount + collateral[i] - healing[i];
        // 偷取生命与伤害同时结算，不触发受伤、减伤或治疗效果。
        if (steal[i] || steal[1-i]) {
            int delta=steal[i]-steal[1-i]-loss;
            if(delta>0)players[i].healHP(delta);else players[i].loseHP(-delta);
        } else if (loss >= 0) {
            DealDamage d(&players[1 - i], &players[i], loss, kindName[int(incoming[i].kind)]);
            d.attack = incoming[i].attack;
            fireEvent(&d, false);
        } else
            fireEvent(new HealHP(&players[i], -loss));
    }
}
