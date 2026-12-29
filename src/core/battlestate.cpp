//战斗与监听器结算
#include "battlestate.h"
#include <algorithm>
#include <iostream>

//血量
void BattleState::loseHP(int amount) {
    hp -= amount;
    if (hp < 0) hp = 0;
}

void BattleState::healHP(int amount) {
    hp += amount;
    if (hp > max_hp) hp = max_hp;
}

//CP
void BattleState::addCP(int amount) {
    cp += amount;
    if (cp > cp_max) cp = cp_max;
}

bool BattleState::spendCP(int amount) {
    if (cp < amount) return false;
    cp -= amount;
    return true;
}

//状态
bool BattleState::hasStatus(const std::string& id) const {    //有无
    auto it = statuses.find(id);
    return it != statuses.end() && it->second > 0;
}

int BattleState::getStatus(const std::string& id) const {    //查询
    auto it = statuses.find(id);
    if (it == statuses.end()) return 0;
    return it->second;
}

void BattleState::setStatus(const std::string& id, int value) {    //设置
    if (limits.count(id)) value = std::min(value,limits.at(id));
    statuses[id] = value;
    if (value < 0) statuses[id] = 0;
}

void BattleState::gotStatus(const std::string& id, int amount) {
    setStatus(id, getStatus(id) + amount);
}

void BattleState::lostStatus(const std::string& id, int amount) {
    statuses[id] -= amount;
    if (statuses[id] < 0) statuses[id] = 0;
}
