#include "black_panther.h"
#include "../core/dice.h"
#include "../core/listener.h"
#include <cctype>

extern BattleState* source;
extern BattleState* target;

bool matchsymbols(const std::vector<std::string>& need,    //字符暴力匹配
    const std::vector<std::string>& symbol){
        std::vector<bool> isused(need.size(),false);    //need里面是不是已经被用来匹配过
        std::vector<bool> isok(need.size(),false);
        for (auto& item : symbol){
            for(int i = 0; i < need.size(); i++){    
                if(isused[i]){    //如果被用过，那就跳过遍历下一个
                    continue;
                }
                if(!isused[i] and (need[i] == item or need[i] == "all")){    //如果没被用过且与所要搜索的值相等
                    isok[i] = true;    //这个数组记录第i个需要的数值是否存在
                    isused[i] = true;    //标记被用过了
                }
            }
        }
        bool is = true; 
        for (bool it : isok){    //对isok数组进行检测，如果有一个false那就不行
            if(it == false){
                is = false;
            }
        }
        return is;
    }


std::vector<std::vector<std::string>> skillmatch(
    std::vector<std::string> numbers,
    std::vector<std::string> symbols,
    std::vector<SkillsDef>skills){
        std::vector<std::vector<std::string>> result;

        for (auto& sk : skills){
            if (sk.type != "active") continue;   //只检测主动技能
            for (auto& v : sk.variants){
                bool num = matchsymbols(v.need,numbers);
                bool symbol = matchsymbols(v.need,symbols);
                if(num !=symbol){
                    result.push_back({sk.id,std::to_string(v.sub)});
                }
            }
        }
        return result;
    }


std::unordered_map<int, std::vector<std::string>> skillMap = {  //选择技能的时候输入数字，匹配技能
    {1,{"claw_strike","1"}},
    {2,{"claw_strike","2"}},
    {3,{"claw_strike","3"}},
    {4,{"stealth_strike","1"}},
    {5,{"meteor_strike","1"}},
    {6,{"meteor_strike","2"}},
    {7,{"heart_shaped_herb","1"}},
    {8,{"ancestral_power","1"}},
    {9,{"jack_of_all_trades","1"}},
    {10,{"wakanda_forever","1"}}
};


void selectskill(std::vector<std::string> choose,
    std::vector<std::vector<std::string>> result){    //choose是skillMap[用户选的数字]
    for (std::vector<std::string> t : result){
        if (choose == t) {
            if (choose[0] == "claw_strike" and choose[1] == "1")       claw_strike_1();
            else if (choose[0] == "claw_strike" and choose[1] == "2")  claw_strike_2();
            else if (choose[0] == "claw_strike" and choose[1] == "3")  claw_strike_3();
            else if (choose[0] == "stealth_strike" and choose[1] == "1")    stealth_strike_1();
            else if (choose[0] == "meteor_strike" and choose[1] == "1")     meteor_strike_small();
            else if (choose[0] == "meteor_strike" and choose[1] == "2")     meteor_strike_big();
            else if (choose[0] == "heart_shaped_herb" and choose[1] == "1") heart_shaped_herb_1();
            else if (choose[0] == "ancestral_power" and choose[1] == "1")   ancestral_power_1();
            else if (choose[0] == "jack_of_all_trades" and choose[1] == "1")jack_of_all_trades_1();
            else if (choose[0] == "wakanda_forever" and choose[1] == "1")   wakanda_forever_1();
        }
    }
}

void claw_strike_1() {    // 3爪
    fireEvent(new DealDamage{source, target, 4, "普通"});
}
void claw_strike_2() {    // 4爪
    fireEvent(new DealDamage{source, target, 6, "普通"});
}
void claw_strike_3() {    // 5爪
    fireEvent(new DealDamage{source, target, 8, "普通"});
}


void stealth_strike_1() {
    fireEvent(new DealDamage{source, target, 3, "不可防御"});
}


void meteor_strike_small() {    //小顺子
    fireEvent(new DealDamage{source, target, 6, "普通"});
    fireEvent(new GainStatus{source, "kinetic_energy", 1});
}

void meteor_strike_big() {    //大顺子
    fireEvent(new DealDamage{source, target, 8, "普通"});
    fireEvent(new GainStatus{source, "kinetic_energy", 2});
}


void heart_shaped_herb_1() {
    fireEvent(new GainStatus{source, "kinetic_energy", 3});
    fireEvent(new GainStatus{source, "vibranium_suit", 1});
}


void ancestral_power_1() {
    fireEvent(new DealDamage{source, target, 4, "不可防御"});
    fireEvent(new GainStatus{source, "kinetic_energy", 2});
}


void jack_of_all_trades_1() {
    RollEvent roll{source, 2};
    fireEvent(&roll, false);

    int clawCount = 0; 
    for (int n : roll.results) {
        if (n <= 3) clawCount++;
        if (n == 6) fireEvent(new GainStatus{source, "kinetic_energy", 2});
    }
    if (clawCount > 0)
        fireEvent(new DealDamage{source, target, 2 * clawCount, "普通"});
}


void wakanda_forever_1() {
    fireEvent(new DealDamage{source, target, 11, "终极"});
    fireEvent(new GainStatus{source, "kinetic_energy", 3});
    fireEvent(new GainStatus{source, "vibranium_suit", 1});
}