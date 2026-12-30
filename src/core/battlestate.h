#pragma once
#include <string>
#include <unordered_map>

struct BattleState {
    std::string name;
    int hp = 0;
    int max_hp = 0;
    int cp = 0;
    int cp_max = 0;
    std::unordered_map<std::string, int> statuses;  // "kinetic_energy" → 层数

    std::unordered_map<std::string, int> limits;

    // -- 血量 --
    void loseHP(int amount);
    void healHP(int amount);

    // -- CP --
    int coalPenalty(int amount,int cost=0) const {
        return amount>0 && cp-cost<cp_max && getStatus("coal")>=4;
    }
    void addCP(int amount);
    bool spendCP(int amount);

    // -- 状态 --
    bool hasStatus(const std::string& id) const;
    int  getStatus(const std::string& id) const;    //获取数量
    void setStatus(const std::string& id, int value);
    void gotStatus(const std::string& id, int amount);
    void lostStatus(const std::string& id, int amount);
};
