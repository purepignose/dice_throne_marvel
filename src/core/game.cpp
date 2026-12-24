#include "game.h"
#include <algorithm>
#include <map>
using namespace std;

Game::Game() {
    initListeners();
    loadHeroData("assets/heroes/black_panther.json", hero);
    for (int i = 0; i < 2; i++) {
        auto &b = p[i];
        b.name = i ? "挑战者" : "房主";
        b.hp = hero.b.hp;
        b.max_hp = b.hp + 10;
        b.cp = hero.b.cp;
        b.cp_max = hero.b.cp_max;
        b.limits = hero.se.status_effect;
        for (int id = 1; id <= 33; id++)
            pile[i].deck.push_back(id);
        shuffle(pile[i].deck.begin(), pile[i].deck.end(), rng);
        draw(i, 4);
    }
    Cards d;
    do {
        d = dice(2);
    } while (d[0] == d[1]);
    active = actor = d[1] > d[0];
    note("先手骰  " + to_string(d[0]) + " : " + to_string(d[1]) + "   " + p[active].name + "先行");
    note("先手跳过首次收入");
}
void Game::note(string line) {
    log.push_front(line);
    if (log.size() > 50)
        log.pop_back();
}
void Game::draw(int i, int n) {
    auto &a = pile[i];
    while (n--) {
        if (a.deck.empty()) {
            if (a.discarded.empty())
                break;
            a.deck.swap(a.discarded);
            shuffle(a.deck.begin(), a.deck.end(), rng);
        }
        a.hand.push_back(a.deck.back());
        a.deck.pop_back();
    }
}
void Game::armor(int i) { fireEvent(new GainStatus(&p[i], suit, 1)); }
void Game::gain(int i, int n) {
    if (n <= 0)
        return;
    auto &b = p[i];
    fireEvent(new GainStatus(&b, energy, n));
    if (b.getStatus(energy) < b.limits.at(energy))
        return;
    b.setStatus(energy, 0);
    fireEvent(new GainCP(&b, 2));
    draw(i, 2);
    bursts.push_back(i);
    note(b.name + "动能爆发  +2 CP  抽 2 张");
    actor = i;
    passes = 0;
}
void Game::stage(Phase next, int who) {
    phase = next;
    actor = bursts.empty() ? who : bursts.front();
    passes = 0;
}
void Game::nextTurn() {
    active = 1 - active;
    turn++;
    faces.clear();
    rolls = 0;
    ultimate = false;
    skill.clear();
    stage(Main, active);
    fireEvent(new GainCP(&p[active], 1));
    draw(active, 1);
    note(p[active].name + "收入  +1 CP  抽 1 张");
}
bool Game::finished() {
    if (p[0].hp && p[1].hp)
        return false;
    result = p[0].hp == p[1].hp ? "双方平局" : p[p[0].hp ? 0 : 1].name + "获胜";
    bursts.clear();
    stage(Over, active);
    note(result);
    return true;
}
void Game::resolve() {
    if (!bursts.empty()) {
        int target = 1 - bursts.front();
        bursts.pop_front();
        int damage = burstDamage;
        burstDamage = 5;
        fireEvent(new DealDamage(nullptr, &p[target], damage, "不可防御"));
        note(p[target].name + "受到爆发伤害 " + to_string(damage));
        if (finished())
            return;
        if (damage)
            gain(target, 1);
        stage(phase, phase == Defense ? 1 - active : active);
        return;
    }
    exchange.apply(p);
    note("房主损失 " + to_string(exchange.incoming[0].amount) + "   挑战者损失 " +
         to_string(exchange.incoming[1].amount));
    if (finished())
        return;
    for (int i : {active, 1 - active}) {
        auto hit = exchange.incoming[i];
        if (hit.amount && hit.kind != Kind::Ultimate)
            gain(i, 1);
    }
    exchange = {};
    ultimate = false;
    stage(After, active);
}
void Game::advance() {
    if (rollingCard && bursts.empty()) {
        finishCardRoll();
        return;
    }
    if (!bursts.empty()) {
        resolve();
        return;
    }
    int d = 1 - active;
    switch (phase) {
    case Main:
        stage(Roll, active);
        roller = active;
        rolls = 3;
        break;
    case Roll:
        stage(After, active);
        break;
    case Declare:
        if (changed) {
            skill.clear();
            stage(Roll, active);
        } else {
            activated = true;
            selectskill();
        }
        break;
    case Extra: {
        int bonus = 0;
        bool vibranium = false, panther = false;
        for (int f : faces) {
            bonus += f <= 3;
            vibranium |= f == 4 || f == 5;
            panther |= f == 6;
        }
        if (vibranium)
            gain(active, 2);
        if (panther)
            draw(active, 1);
        startAttack(6 + bonus);
        break;
    }
    case Attack:
        if (exchange.incoming[d].canDefend()) {
            roller = d;
            faces.clear();
            defRolls = 1;
            stage(Defense, d);
        } else
            stage(Final, active);
        break;
    case Defense: {
        int counter = count_if(faces.begin(), faces.end(), [](int n) { return n <= 3; });
        exchange.incoming[active] = {counter, Kind::Normal, false};
        note("巴申卡的荣耀  反击 " + to_string(counter));
        stage(Final, active);
        break;
    }
    case Final:
        resolve();
        break;
    case After:
        if (pile[active].hand.size() > 6)
            stage(Discard, active);
        else
            nextTurn();
        break;
    case Discard:
        nextTurn();
        break;
    default:
        break;
    }
}

vector<Move> Game::moves() {
    vector<Move> out;
    if (phase == Over)
        return out;
    if (spinning) {
        out.push_back({-5, "停骰", spinning});
        return out;
    }
    if (extraCard) {
        cardMoves(out, extraCard);
        if (extraCard == 12)
            out.push_back({-4, "结束重投"});
        return out;
    }
    for (int id : pile[actor].hand)
        cardMoves(out, id);
    if (!bursts.empty()) {
        if (actor != bursts.front() && p[actor].hasStatus(suit) && burstDamage)
            out.push_back({-3, "战甲抵挡 3 点"});
    } else {
        if (!rollingCard && phase == Roll && actor == active && !passes) {
            if (rolls > 0)
                out.push_back({-1, faces.empty() ? "投掷五骰" : "重投未锁定骰子"});
            if (!faces.empty()) {
                int k = 0;
                for (auto &match : matches()) {
                    string name = "豹之反应";
                    for (auto &sk : hero.sd)
                        if (sk.id == match[0])
                            name = sk.name;
                    if (match[0] == "claw_strike")
                        name += " · " + to_string(2 + stoi(match[1])) + " 爪";
                    if (match[0] == "meteor_strike")
                        name += match[1] == "1" ? " · 小顺" : " · 大顺";
                    out.push_back({-2, name, k++});
                }
            }
        }
        if (phase == Defense && actor == roller && defRolls && !passes)
            out.push_back({-1, faces.empty() ? "投掷防御骰" : "重投防御骰"});
        if (phase == Defense && faces.empty())
            return out;
        if (!rollingCard && phase == Final && p[actor].hasStatus(suit) &&
            exchange.incoming[actor].preventable())
            out.push_back({-3, "战甲抵挡 3 点"});
        if (phase == Discard && pile[active].hand.size() > 6)
            return out;
    }
    if (phase == Roll && !passes && faces.empty() && bursts.empty())
        return out;
    string label = "结束响应";
    if (!passes && bursts.empty() && !rollingCard) {
        const string labels[] = {"进入投掷", "放弃进攻", "确认技能", "确认骰面", "继续结算",
                                 "确认防御", "确认伤害", "结束回合", "结束回合"};
        label = labels[phase];
    }
    if (rollingCard && !passes)
        label = "确认卡牌骰";
    if (phase == Declare && changed && bursts.empty())
        label = "重新选择技能";
    out.push_back({0, label});
    return out;
}

// 摇动时只允许投骰者停骰。直到收到停骰指令才产生随机结果。
bool Game::act(int who, int index, int mask) {
    if (spinning) {
        if (who != actor)
            return false;
        if (index != 0)
            return false;
        activated = false;
        stopped = spinning;
        played = 0;
        declared.clear();
        int count = 0;
        for (int bits = stopped; bits; bits &= bits - 1)
            ++count;
        RollEvent event(&p[roller], count);
        fireEvent(&event, false);
        int n = 0;
        for (int k = 0; k < int(faces.size()); k++)
            if (stopped & (1 << k))
                faces[k] = event.results[n++];
        spinning = 0;
        string line = p[roller].name + "掷出  ";
        for (int f : faces)
            line += to_string(f) + " ";
        note(line);
        actor = resumeActor;
        return true;
    }
    if (!perform(who, index, mask))
        return false;
    stopped = 0;
    if (spinning) {
        resumeActor = actor;
        actor = roller;
        for (int i = 0; i < int(faces.size()); i++)
            if (spinning & (1 << i))
                faces[i] = 0;
    }
    return true;
}

bool Game::perform(int who, int index, int mask) {
    if (who != actor)
        return false;
    auto options = moves();
    if (index < 0 || index >= int(options.size()))
        return false;
    auto m = options[index];
    activated = false;
    spinning = played = held = 0;
    declared.clear();
    if (m.group == 0) {
        if (phase == Discard && bursts.empty()) {
            advance();
            return true;
        }
        if (++passes >= 2 || ultimate) {
            passes = 0;
            advance();
        } else
            actor = 1 - actor;
        return true;
    }
    if (m.group == -1) {
        int size = phase == Roll ? hero.b.dicenum : 3 + pile[roller].has(26);
        if (mask < 0 || mask >= (1 << size) - 1 || (faces.empty() && mask))
            return false;
        if (phase == Roll)
            --rolls;
        else
            --defRolls;
        spinning = ((1 << size) - 1) & ~mask;
        held = mask;
        faces.resize(size);

        return true;
    }
    if (m.group == -2) {
        auto key = matches()[m.x];
        skill = key[0];
        sub = stoi(key[1]);
        changed = false;
        declared = announcedSkill = m.text;
        note(p[active].name + "宣告 " + m.text);
        stage(Declare, 1 - active);
        return true;
    }
    if (m.group == -3) {
        fireEvent(new LoseStatus(&p[actor], suit, 1));
        if (bursts.empty())
            exchange.incoming[actor].prevent(3);
        else
            burstDamage = max(0, burstDamage - 3);
        note(p[actor].name + "消耗振金战甲");
    } else if (m.group == -4)
        extraCard = 0;
    else
        play(m);
    if (!extraCard) {
        passes = 0;
        if (!bursts.empty())
            actor = bursts.front();
        else
            actor = phase == Defense ? roller : active;
    }
    return true;
}

json Game::view(int who) {
    json j = {{"me", who},
              {"actor", actor},
              {"active", active},
              {"turn", turn},
              {"phase", phase},
              {"dice", faces},
              {"spin", spinning},
              {"stopped", stopped},
              {"held", held},
              {"played", played},
              {"declared", declared},
              {"activated", activated},
              {"announcement", announcedSkill},
              {"changed", changed},
              {"passes", passes},
              {"rolls", phase == Defense ? defRolls : rolls},
              {"log", log},
              {"result", result},
              {"hand", pile[who].hand},
              {"rolling", rollingCard},
              {"extra", !spinning && actor == who ? extraCard : 0},
              {"skill", skill},
              {"burst", !bursts.empty()},
              {"roller", roller},
              {"moves", json::array()}};
    for (int i = 0; i < 2; i++) {
        auto &b = p[i];
        auto &c = pile[i];
        auto hit = exchange.incoming[i];
        int amount = bursts.empty() ? hit.amount : (i == bursts.front() ? 0 : burstDamage);
        json tray = json::array();
        std::map<std::string, int> ordered(b.statuses.begin(), b.statuses.end());
        for (const auto &[id, count] : ordered)
            if (count > 0)
                tray.push_back(
                    {{"id", id}, {"count", count}, {"max", b.limits.count(id) ? b.limits.at(id) : 0}});
        j["players"].push_back({{"name", b.name},
                                {"tray", tray},
                                {"hp", b.hp},
                                {"cp", b.cp},
                                {"energy", b.getStatus(energy)},
                                {"cap", b.limits[energy]},
                                {"armor", b.hasStatus(suit)},
                                {"cards", c.hand.size()},
                                {"deck", c.deck.size()},
                                {"used", c.discarded},
                                {"up", c.upgrades},
                                {"hit", amount},
                                {"kind", !bursts.empty()                  ? "爆发"
                                         : hit.kind == Kind::Ultimate     ? "终极"
                                         : hit.kind == Kind::Undefendable ? "不可防御"
                                         : hit.attack                     ? "攻击"
                                                                          : "反击"}});
    }
    if (actor == who) {
        vector<Strings> ready;
        for (auto &m : moves()) {
            json option = {m.group, m.text, m.x, m.y};
            if (m.group == -2) {
                if (ready.empty())
                    ready = matches();
                option.push_back(ready.at(m.x)[0]);
                option.push_back(stoi(ready.at(m.x)[1]));
            }
            j["moves"].push_back(option);
        }
    }
    return j;
}
