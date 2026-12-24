//json加载
#include "../../json.hpp"
#include "herodata.h"
#include <fstream>
#include <stdexcept>

void loadHeroData(const std::string& path, HeroData& out){
    std::ifstream file(path);    // 打开文件
    if (!file) throw std::runtime_error("Cannot read " + path);
    out = {};
    json j;
    file >> j;    // 把整个文件读进 j
    out.b.hp = j["hp"];
    out.b.cp = j["cp"];
    out.b.cp_max = j["cp_max"];
    out.b.dicenum = j["dice_count"];

    for (auto& item : j["status_effects"]){   //不需要name，那是给自己看的
        std::string a = item["id"];
        out.se.status_effect[a] = item["max"];
    }

    for (auto& item : j["dice_faces"]){
        int a = item["value"];
        out.d.diceface[a] = item["symbol"];
    }

    for (auto& item : j["files"]){
        std::string a = item["sprite"];
        out.fl.filelocation[a] = item["location"];
    }

    for (auto& sk : j["skills"]) {
        SkillsDef skill;
        skill.name = sk["name"];
        skill.id   = sk["id"];
        skill.type = sk["type"];

        //技能变体
        for (auto& v : sk["variants"]) {
            SkillVariants sv;
            sv.sub = v["sub"];
    
            //need：可能是 "claw" 也可能是 1,2,3（顺子）
            for (auto& n : v["need"]) {
                if (n.is_string())
                    sv.need.push_back(n.get<std::string>());     // "claw" "hero" "all"
                else
                    sv.need.push_back(std::to_string(n.get<int>()));  // 1→"1", 2→"2"
            }

            skill.variants.push_back(sv);
        }

        out.sd.push_back(skill);
    }

}
