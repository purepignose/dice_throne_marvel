#pragma once
#include <vector>
#include <string>
#include "../data/herodata.h"

// 匹配可用技能，返回 [技能名, sub编号] 的二维数组
std::vector<std::vector<std::string>> skillmatch(
    std::vector<std::string> numbers,
    std::vector<std::string> symbols,
    std::vector<SkillsDef> skills);

void selectskill(
    std::vector<std::string> choose,
    std::vector<std::vector<std::string>> result);

// 技能实现（在 cpp 中 selectskill 之后定义，这里前置声明供调用）
void claw_strike_1();
void claw_strike_2();
void claw_strike_3();
void stealth_strike_1();
void meteor_strike_small();
void meteor_strike_big();
void heart_shaped_herb_1();
void ancestral_power_1();
void jack_of_all_trades_1();
void wakanda_forever_1();