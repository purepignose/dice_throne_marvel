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
vector<Strings> Game::rawMatches() {
    if (heroes[active] != Panther) {
        vector<Strings> out;
        heroMoves(out);
        return out;
    }
    const auto own = natural();
    auto symbols = dice_id(own, hero.d.diceface);
    // 借来的女巫骰可满足通配格，不能提供黑豹符号。
    symbols.resize(faces.size(), "foreign");
    auto result = skillmatch(dice_textures(faces), symbols, hero.sd);
    if (pile[active].has(24) && count(own.begin(), own.end(), 6) >= 3)
        result.push_back({"reflex", "1"});
    return result;
}
void Game::startAttack(int amount, Kind kind, bool charged) {
    if (phase == Over)
        return;
    // 黑豹在技能激活时达到动能上限，先单独结算爆发。被爆发击败的目标不再受攻击。
    if (heroes[active] == Panther && !bursts.empty()) {
        afterDamage([=] { startAttack(amount, kind, charged); });
        return;
    }
    flags[active]["madeAttack"]=1;
    if(countStatus(active,"truce")){
        note("休战 · 本次进攻不造成伤害");
        exchange={};ultimate=false;
        stage(After,active);
        return;
    }
    int base = amount;
    int bolts = charged ? countStatus(active, "bolt") : 0;
    amount += bolts;
    if (heroes[active] == Widow && pile[active].upgrades.size() >= 5 && kind != Kind::Pure)
        amount++;
    if(kind==Kind::Normal && flags[active]["flying"])kind=Kind::Undefendable;
    if (kind == Kind::Normal && countStatus(1 - active, "web")) {
        p[1 - active].lostStatus("web", 1);
        kind = Kind::Undefendable;
    }
    auto &hit = exchange.incoming[1 - active];
    hit = {amount, kind, true};
    DealDamage event(&p[active], &p[1 - active], amount, kindName[int(kind)]);
    event.preview = true;
    fireEvent(&event, false);
    hit.amount = event.cancelled ? 0 : event.amount;
    hit.base = base;
    if (charged) hit.boltBonus = bolts;
    if (amount != base + bolts) hit.modifiers = "   升级奖励 +1";
    if (amount != hit.amount)
        hit.modifiers += hit.amount > amount ? "   动能 +" + to_string(hit.amount - amount) : "   取消";
    if(heroes[active]==Huntress && nyraActive[active]) hit.modify(2,"妮拉");
    if (countStatus(1-active,"bounty")) {
        fireEvent(new GainCP(&p[active],1));
        hit.modify(1,"悬赏");
        note("悬赏 · "+p[active].name+" 获得 1 CP");
    }
    hit.syncTarget(countStatus(1 - active, "target"));
    if(flags[active]["glareHalf"] && kind!=Kind::Ultimate)hit.halve("眩光");
    if(int n=countStatus(active,"wither"))hit.modify(-n,"凋零");
    if (int shame=countStatus(active,"dishonor")) {
        if(kind!=Kind::Ultimate) hit.modify(-shame,"耻辱");
        p[active].setStatus("dishonor",0);
        note("发动伤害能力 · 移除全部耻辱");
    }
    note("攻击伤害 " + to_string(hit.amount) + "  " +
         (kind == Kind::Normal ? "可防御" : kindName[int(kind)]));
    stage(Attack, active);
}
void Game::selectskill() {
    if (heroes[active] != Panther) {
        heroSkill();
        return;
    }
    auto symbolsForPower = natural();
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
        if (upgrades.has(20)) {
            int n = count_if(symbolsForPower.begin(), symbolsForPower.end(),
                             [](int f) { return f == 4 || f == 5; });
            gain(active, n);
            afterDamage([=] {
                armor(active);
                stage(After, active);
            });
        } else {
            armor(active);
            gain(active, 3);
            stage(After, active);
        }
    } else if (skill == "ancestral_power") {
        armor(active);
        gain(active, 2);
        startAttack(upgrades.has(24) ? 6 : 4, Kind::Undefendable);
    } else if (skill == "reflex") {
        gain(active, 4);
        stage(After, active);
    } else if (skill == "jack_of_all_trades") {
        stage(Extra, active);
        rollFor(active, 2 + upgrades.has(23), "多面手", [this](Cards result) {
            int bonus = 0;
            bool vibranium = false, panther = false;
            for (int f : result) {
                bonus += f <= 3;
                vibranium |= f == 4 || f == 5;
                panther |= f == 6;
            }
            if (vibranium) gain(active, 2);
            if (panther) draw(active, 1);
            startAttack(6 + bonus);
        });
    } else if (skill == "wakanda_forever") {
        ultimate = true;
        armor(active);
        gain(active, 3);
        startAttack(11, Kind::Ultimate);
    }
}
