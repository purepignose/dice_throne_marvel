#include "black_panther.h"
#include <algorithm>

bool matchsymbols(const Strings &need, const Strings &faces) {
    if (need.size() > faces.size())
        return false;
    std::unordered_map<std::string, int> count;
    for (const auto &face : faces)
        ++count[face];
    for (const auto &slot : need)
        if (slot != "all" && --count[slot] < 0)
            return false;
    return true;
}

std::vector<Strings> skillmatch(const Strings &numbers, const Strings &symbols,
                                const std::vector<SkillsDef> &skills) {
    std::vector<Strings> matches;
    for (const auto &skill : skills) {
        if (skill.type != "active")
            continue;
        for (const auto &variant : skill.variants) {
            if (!matchsymbols(variant.need, numbers) && !matchsymbols(variant.need, symbols))
                continue;
            Strings key{skill.id, std::to_string(variant.sub)};
            if (std::find(matches.begin(), matches.end(), key) == matches.end())
                matches.push_back(key);
        }
    }
    return matches;
}

#include "../core/game.h"
using namespace std;
vector<Strings> Game::matches() {
    auto symbols = dice_id(faces, hero.d.diceface);
    auto result = skillmatch(dice_textures(faces), symbols, hero.sd);
    if (pile[active].has(24) && count(faces.begin(), faces.end(), 6) >= 3)
        result.push_back({"reflex", "1"});
    return result;
}
void Game::startAttack(int amount, Kind kind) {
    auto &hit = exchange.incoming[1 - active];
    hit = {amount, kind, true};
    DealDamage event(&p[active], &p[1 - active], amount, kindName[int(kind)]);
    event.preview = true;
    fireEvent(&event, false);
    hit.amount = event.cancelled ? 0 : event.amount;
    note("攻击伤害 " + to_string(hit.amount) +
         (kind == Kind::Normal ? "  可防御"
          : ultimate           ? "  终极"
                               : "  不可防御"));
    stage(Attack, active);
}
void Game::selectskill() {
    auto &upgrades = pile[active];
    if (skill == "claw_strike") {
        if (upgrades.has(19))
            for (int i = 1; i <= 6; i++)
                if (count(faces.begin(), faces.end(), i) >= 3) {
                    gain(active, 1);
                    break;
                }
        startAttack(3 + sub + upgrades.has(19));
    } else if (skill == "stealth_strike") {
        startAttack(3 + upgrades.has(21), Kind::Undefendable);
    } else if (skill == "meteor_strike") {
        gain(active, sub);
        startAttack(4 + 2 * sub + upgrades.has(22));
    } else if (skill == "heart_shaped_herb") {
        armor(active);
        gain(active, upgrades.has(20)
                         ? count_if(faces.begin(), faces.end(), [](int f) { return f == 4 || f == 5; })
                         : 3);
        stage(After, active);
    } else if (skill == "ancestral_power") {
        armor(active);
        gain(active, 2);
        startAttack(upgrades.has(24) ? 6 : 4, Kind::Undefendable);
    } else if (skill == "reflex") {
        gain(active, 4);
        stage(After, active);
    } else if (skill == "jack_of_all_trades") {
        faces.assign(2 + upgrades.has(23), 0);
        spinning = (1 << faces.size()) - 1;
        roller = active;
        stage(Extra, active);
    } else if (skill == "wakanda_forever") {
        ultimate = true;
        armor(active);
        gain(active, 3);
        startAttack(11, Kind::Ultimate);
    }
}
