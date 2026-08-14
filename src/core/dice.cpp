//骰子结算
#include "dice.h"
#include <random>

std::vector<int> dice(int count) {
    static std::mt19937 rng(std::random_device{}());    //生成随机数
    std::uniform_int_distribution<int> dist(1, 6);   

    std::vector<int> result;
    for (int i = 0; i < count; i++){
        result.push_back(dist(rng));
    }
    return result;
}


std::vector<std::string> dice_id(
    std::vector<int> number, 
    std::unordered_map<int, std::string> map){    //骰子数转换为symbol
    std::vector<std::string> result;
    for(int num : number){
        std::string str = map[num];
        result.push_back(str);
    }
    return result;
}


std::vector<std::string> dice_textures(    //骰子数转换为数字的字符数组
    const std::vector<int>& number){
    std::vector<std::string> result;
    for (int num : number) {
        result.push_back(std::to_string(num));
    }
    return result;
}


std::vector<std::string> dice_locate(    //找到纹理文件所在位置
    std::vector<int> number,
    std::unordered_map<std::string, std::string> filelocation){
    std::vector<std::string> result;
    for (int num : number) {
        std::string key = "dice_" + std::to_string(num);
        result.push_back(filelocation[key]);
    }
    return result;
}