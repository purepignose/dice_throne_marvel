#pragma once
#include <vector>
#include <random>
#include <string>
#include <unordered_map>

// 投 count 个 D6，返回数值数组 如 [1,3,5,5,6]
std::vector<int> dice(int count, std::mt19937 &rng);

// 数值转符号   [1,3,5,5,6] + map → ["claw","claw","vibranium","vibranium","hero"]
std::vector<std::string> dice_id(std::vector<int> number, std::unordered_map<int, std::string> map);

std::vector<std::string> dice_textures(
    const std::vector<int>& numbers);

std::vector<std::string> dice_locate(
    std::vector<int> number,
    std::unordered_map<std::string, std::string> filelocation);