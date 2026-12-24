#pragma once
#include "../data/herodata.h"
using Strings = std::vector<std::string>;
bool matchsymbols(const Strings &need, const Strings &faces);
std::vector<Strings> skillmatch(const Strings &numbers, const Strings &symbols,
                                const std::vector<SkillsDef> &skills);
