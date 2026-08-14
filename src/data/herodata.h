#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "../../json.hpp"

using json = nlohmann::json;

struct DiceFace{      //骰子对应关系
    std::unordered_map <int , std::string> diceface;
};

struct Basic{    //基本信息
    int hp;
    int cp;
    int cp_max;
    int dicenum;
};


struct StatusEffectDef{    //状态（动能和龟壳）
    std::unordered_map<std::string , int> status_effect;
};

struct SkillVariants{    //技能变体
    int sub;
    std::vector<std::string> need;
};


struct SkillsDef{    //技能释放条件
    std::string name;
    std::string id;
    std::string type;
    std::vector<SkillVariants> variants;
};

struct FileLocation{    //图片素材位置
    std::unordered_map <std::string,std::string> filelocation;
};

struct HeroData{   //把以上全部综合
    DiceFace d;
    Basic b;
    StatusEffectDef se;
    std::vector<SkillsDef> sd;
    FileLocation fl;
};

void loadHeroData(const std::string& path, HeroData& out) ;
    // 打开 JSON，一次填满 out.b, out.d, out.se, out.sv, out.se,out.fl

    //输出的数据结构示例
/*bp.sd  →  vector<SkillsDef>，长度 10

  [0] SkillsDef { name="振金爪击",       id="claw_strike",       type="active"
         variants = [
           {sub=1, need=["claw","claw","claw","all","all"]}
           {sub=2, need=["claw","claw","claw","claw","all"]}
           {sub=3, need=["claw","claw","claw","claw","claw"]}
         ]}

  [1] SkillsDef { name="隐形突袭",       id="stealth_strike",    type="active"
         variants = [
           {sub=1, need=["claw","claw","hero","hero","all"]}
         ]}

  [2] SkillsDef { name="流星一击",       id="meteor_strike",     type="active"
         variants = [
           {sub=1, need=["1","2","3","4","all"]}
           {sub=2, need=["2","3","4","5","all"]}
           {sub=3, need=["3","4","5","6","all"]}
           {sub=4, need=["1","2","3","4","5"]}
           {sub=5, need=["2","3","4","5","6"]}
         ]}

  [3] SkillsDef { name="心形草",          id="heart_shaped_herb", type="active"
         variants = [
           {sub=1, need=["vibranium","vibranium","vibranium","all","all"]}
         ]}

  [4] SkillsDef { name="先祖之力",        id="ancestral_power",  type="active"
         variants = [
           {sub=1, need=["hero","hero","hero","hero","all"]}
         ]}

  [5] SkillsDef { name="多面手",          id="jack_of_all_trades",type="active"
         variants = [
           {sub=1, need=["claw","claw","vibranium","vibranium","hero"]}
         ]}

  [6] SkillsDef { name="瓦坎达万岁！",    id="wakanda_forever",  type="active"
         variants = [
           {sub=1, need=["hero","hero","hero","hero","hero"]}
         ]}

  [7] SkillsDef { name="能量吸收",        id="energy_absorption",type="passive"
         variants = [] }

  [8] SkillsDef { name="巴申卡的荣耀",    id="bashengas_glory",  type="passive"
         variants = [] }

  [9] SkillsDef { name="动能被动技",      id="kinetic_energy_outburst",type="passive"
         variants = [] }*/