#include "ui.h"
#include <algorithm>
#include <stdexcept>
#include <fstream>
#include <cmath>
using namespace std;
namespace {
float easeOut(float);
}
namespace {
using C = sf::Color;
const C bg(13, 12, 25), panel(28, 25, 47), ink(246, 243, 252), soft(194, 186, 214), gold(255, 211, 106),
    violet(171, 133, 255), lineColor(72, 64, 98), teal(91, 231, 198), rose(255, 135, 153);
string root = "assets/charactors/black_panther/";
string card(int n) { return "cards/" + string(n < 10 ? "0" : "") + to_string(n) + ".png"; }
string str(const json &j) { return j.get<string>(); }
string num(const json &j) { return to_string(j.get<int>()); }
} // namespace
UI::UI(sf::RenderTarget &target, Link &l) : screen(target), link(l) {
    ifstream file("assets/heroes/black_panther.json");
    json data;
    file >> data;
    for (auto &entry : data["status_effects"])
        catalog[str(entry["id"])] = entry;
    for (int k = 1; k <= 6; k++) {
        auto &tex = textures["dice/" + to_string(k) + ".png"];
        if (!tex.loadFromFile(root + "dice/" + to_string(k) + ".png"))
            throw runtime_error("Missing dice");
        tex.setSmooth(true);
        tex.generateMipmap();
    }
    if (!regular.loadFromFile("C:/Windows/Fonts/msyh.ttc") ||
        !bold.loadFromFile("C:/Windows/Fonts/msyhbd.ttc"))
        throw runtime_error("Microsoft YaHei font missing");
}
void UI::box(float x, float y, float w, float h, C fill, C border, float line) {
    if (checkingOutside && over(x, y, w, h))
        inside = true;
    sf::RectangleShape shape({w, h});
    shape.setPosition(x, y);
    shape.setFillColor(fill);
    shape.setOutlineThickness(-line);
    shape.setOutlineColor(border);
    screen.draw(shape);
}
void UI::text(string s, float x, float y, int size, C color, bool strong, float width, bool centered) {
    sf::Text label(sf::String::fromUtf8(s.begin(), s.end()), strong ? bold : regular, size);
    label.setFillColor(color);
    auto bounds = label.getLocalBounds();
    float scale = width > 0 && bounds.width > width ? width / bounds.width : 1;
    label.setScale(scale, scale);
    label.setPosition(round(x - (centered ? bounds.width * scale / 2 : 0)),
                      round(y - (bounds.top + bounds.height / 2) * scale));
    if (checkingOutside && label.getGlobalBounds().contains(mouse))
        inside = true;
    screen.draw(label);
}
void UI::pic(string path, float x, float y, float w, float h, sf::IntRect crop, int opacity) {
    if (checkingOutside && over(x, y, w, h))
        inside = true;
    auto &t = textures[path];
    if (!t.getSize().x) {
        if (!t.loadFromFile(root + path))
            throw runtime_error("Missing asset: " + path);
        t.setSmooth(true);
        t.generateMipmap();
    }
    sf::Sprite sprite(t);
    if (crop.width)
        sprite.setTextureRect(crop);
    sprite.setScale(w / sprite.getLocalBounds().width, h / sprite.getLocalBounds().height);
    sprite.setPosition(x, y);
    sprite.setColor(C(255, 255, 255, opacity));
    screen.draw(sprite);
}
bool UI::over(float x, float y, float w, float h) { return sf::FloatRect(x, y, w, h).contains(mouse); }
bool UI::button(string s, float x, float y, float w, float h, bool bright, int size) {
    bool hot = over(x, y, w, h);
    box(x, y, w, h, bright ? (hot ? ink : gold) : (hot ? C(74, 55, 109) : C(46, 40, 70)),
        hot      ? gold
        : bright ? gold
                 : lineColor);
    if (bright) {
        gradient(x + 1, y + 1, w - 2, h - 2, hot ? ink : C(255, 226, 144), hot ? gold : C(244, 175, 65));
        box(x + 1, y + h - 4, w - 2, 3, C(157, 93, 38));
        if (!reduced) {
            float sweep = fmod(now * .49f, 1.f) * 1.8f - .4f;
            for (int k = 0; k < 24; ++k) {
                float left = x + w * sweep + k * 2;
                if (left > x && left < x + w - 2)
                    box(left, y + 2, 2, h - 6, C(255, 255, 255, int(65 * sin(3.14159f * k / 24))));
            }
        }
    } else {
        gradient(x + 1, y + 1, w - 2, h - 2, C(177, 135, 245, hot ? 65 : 27), C(12, 9, 28, 44));
        if (hot)
            box(x, y, 3, h, gold);
    }
    text(s, x + w / 2, y + h / 2, size, bright ? bg : ink, true, w - 16, true);
    return hot && clicked;
}
void UI::lobby() {
    pic("skills/introduce.png", 650, 0, 790, 900, {35, 20, 1390, 1250});
    for (int i = 0; i < 320; i++)
        box(650 + i, 0, 1, 900, C(13, 12, 25, 255 - i * 255 / 320));
    box(92, 108, 56, 5, gold);
    text("D I C E   T H R O N E    /    01", 92, 152, 20, gold, true);
    text("黑豹对决", 84, 242, 88, ink, true);
    text("局域网双人对战     /     33 张卡牌     /     50 生命", 94, 330, 21, soft);
    if (link.waiting) {
        text("等待挑战者加入", 94, 438, 30, ink, true);
        text(link.ip, 90, 516, 54, gold, true);
        text("在对方电脑上输入上方地址，点击加入对局。", 94, 592, 20, soft);
        if (button("取消开房", 94, 670, 220, 58))
            link.close();
    } else if (link.online) {
        text("正在同步对局…", 94, 456, 26, ink);
        if (button("断开", 94, 540, 220, 58))
            link.close();
    } else {
        if (button("创建房间", 94, 402, 474, 68, true, 24))
            link.open();
        text("房主 IPv4 地址", 94, 535, 18, soft);
        if (clicked) {
            bool field = over(94, 563, 278, 62);
            if (field && !focus && addr == "127.0.0.1")
                addr.clear();
            focus = field;
        }
        box(94, 563, 278, 62, panel, focus ? gold : lineColor, 2);
        text(addr + (focus ? "|" : ""), 110, 594, 24, ink, false, 250);
        if (button("加入对局", 386, 563, 182, 62))
            link.join(addr);
        text(link.error, 94, 674, 19, rose, false, 550);
        if (button("角色介绍     ›", 94, 720, 180, 48)) {
            focus = false;
            info = 2;
            zoom = 0;
        }
    }
    soundControl(399, 742);
    text("同一局域网   ·   TCP 47826       同机测试可用 127.0.0.1", 94, 834, 17, soft);
}
void UI::player(int i, float x) {
    auto &j = link.state;
    auto &b = j["players"][i];
    bool mine = j["me"] == i;
    gradient(x, 18, 690, 99, j["active"] == i ? C(60, 40, 92) : C(40, 34, 67), panel);
    box(x, 18, 690, 99, C::Transparent, lineColor);
    box(x, 18, 690, 2, j["active"] == i ? gold : lineColor);
    box(x, 18, 5, 99, j["active"] == i ? gold : lineColor);
    text(str(b["name"]) + (mine ? "  ·  你" : "  ·  对手"), x + 20, 44, 21, ink, true);
    text(num(b["hp"]) + " HP", x + 20, 80, 24, teal, true);
    auto f = feedback[i];
    float hp = b["hp"].get<int>();
    float shown = reduced ? hp : hp - f.hp * (1 - easeOut((now - f.hpAt) / .58f));
    box(x + 113, 74, 137, 11, bg);
    box(x + 113, 74, 137 * max(hp, shown) / 60, 11, rose);
    box(x + 113, 74, 137 * min(hp, shown) / 60, 11, hp <= 10 ? rose : teal);
    for (int k = 1; k < 6; k++)
        box(x + 113 + k * 137.f / 6, 74, 2, 11, panel);
    text(num(b["cp"]) + " CP", x + 203, 44, 20, gold, true);
    tray(i, x + 272);
    text("手牌 " + num(b["cards"]) + "    牌库 " + num(b["deck"]), x + 470, 43, 18, soft);
    if (button("升级 " + to_string(b["up"].size()), x + 466, 65, 94, 36, false, 16))
        info = 3 + i;
    if (button("弃牌 " + to_string(b["used"].size()), x + 570, 65, 100, 36, false, 16))
        info = 5 + i;
}

void UI::table() {
    auto &j = link.state;
    auto &moves = j["moves"];
    int me = j["me"], actor = j["actor"], phase = j["phase"];
    bool mine = actor == me;
    player(me, 18);
    player(1 - me, 732);
    if (button("我的面板", 22, 190, 120, 35, !opponent, 16))
        switchPanel(false);
    if (button("对方面板", 154, 190, 120, 35, opponent, 16))
        switchPanel(true);
    soundControl(592, 192);
    if (button(reduced ? "F8 精简" : "F8 动效", 744, 192, 88, 32, false, 15)) {
        reduced = !reduced;
        stopAt = now;
    }
    pic("main.png", 18, 128, 834, 509);
    if (!reduced) {
        // 沿人物背后的光环游走，不盖住技能面板。
        for (int k = 0; k < 34; ++k) {
            float angle = k * 2.4f + now * .32f;
            float radius = 142 + 8 * sin(k + now * 1.4f);
            float x = 431 + cos(angle) * radius, y = 337 + sin(angle) * radius;
            if (y < 198 || y > 460)
                continue;
            sf::Color tint = k % 2 ? gold : teal;
            tint.a = sf::Uint8(122 + 99 * sin(now * 2 + k));
            box(x, y, 3, 3, tint);
            tint.a /= 5;
            box(x - 3, y - 3, 9, 9, tint);
        }
    }
    tiles(18, 128, 834, 509, !info && !selected && !leaving);
    if (opponent)
        box(18, 226, 834, 411, C::Transparent, gold, 2);
    if (!reduced && now - switchedAt < .32f) {
        float progress = easeOut((now - switchedAt) / .32f);
        gradient(18, 226 + 350 * progress, 834, 60, C(180, 155, 255, 70 * (1 - progress)), C::Transparent);
    }
    if (button("面板放大", 22, 146, 120, 40))
        info = 1;
    if (button("角色介绍", 154, 146, 120, 40)) {
        info = 2;
        zoom = 0;
    }
    if (button("对局记录", 592, 146, 120, 40))
        info = 7;
    if (button("离开", 724, 146, 108, 40))
        leaving = true;
    gradient(866, 132, 556, 510, C(49, 34, 78), C(23, 20, 42));
    box(866, 132, 556, 510, C::Transparent, lineColor);
    box(866, 132, 556 * (reduced ? 1 : easeOut((now - phaseAt) / .38f)), 3, mine ? teal : violet);
    phaseHeader();
    auto d = j["dice"].get<Cards>();
    int pass = -1, roll = -1, shield = -1, endEdit = -1;
    vector<int> skills;
    for (int k = 0; k < int(moves.size()); k++) {
        int g = moves[k][0];
        if (g == 0)
            pass = k;
        if (g == -1)
            roll = k;
        if (g == -2)
            skills.push_back(k);
        if (g == -3)
            shield = k;
        if (g == -4)
            endEdit = k;
    }
    int n = d.size();
    if (n && ((phase >= Roll && phase <= Final) || j["rolling"] != 0)) {
        for (int k = 0; k < n; k++) {
            float x = 886 + k * 104;
            bool lock = mask & (1 << k);
            if (roll >= 0 && clicked && over(x, 269, 92, 92)) {
                mask ^= 1 << k;
                lockAt[k] = now;
            }
            reel(k, d[k], x);
            shock(x + 46, 315, now - lockAt[k], 63, lock ? gold : teal);
            if (running & (1 << k))
                continue;
            if (!reduced && now < stopAt && (spinBits & (1 << k)))
                continue;
            bool canEdit = any_of(moves.begin(), moves.end(), [&](const json &move) {
                int id = move[0];
                return (id == 8 || id == 11 || id == 12 || id == 13 || id == 14 || id == 16 || id == 18) &&
                       move[2] == k;
            });
            if (lock || canEdit)
                dieGlow(x, 269, 92, lock, over(x, 269, 92, 92));
            else
                box(x, 269, 92, 92, C::Transparent, over(x, 269, 92, 92) ? violet : lineColor, 2);
            if (lock) {
                box(x, 338, 92, 23, gold);
                text("锁定", x + 46, 350, 14, bg, true, 0, true);
            }
        }
    } else {
        string message = phase == Main || phase == After ? "出售任意手牌可获得 1 CP"
                         : phase == Defense              ? "巴申卡的荣耀 · 防御投掷"
                         : phase == Discard              ? "回合结束时可保留 6 张手牌"
                                                         : "进攻投掷 · 5 颗骰子";
        text(message, 886, 301, 20, gold, true, 500);
        text(phase == Main || phase == After ? "金边手牌可使用，悬停查看效果。"
             : phase == Defense              ? "普通攻击允许防御，反击与来袭伤害同时结算。"
                                             : "双方确认后会自动进入下一步。",
             886, 341, 17, soft, false, 510);
    }
    bool spinning = running || (now < stopAt && !reduced);
    if (spinning) {
        skills.clear();
        pass = roll = shield = endEdit = -1;
        if (running)
            stopControls();
        else {
            text("骰子落定", 886, 397, 21, gold, true);
            box(886, 439, 510, 4, lineColor);
            box(886, 439, 510 * (now - spinStart) / (stopAt - spinStart), 4, gold);
        }
    }
    int count = 0;
    if (!spinning)
        for (int i : {me, 1 - me}) {
            auto &b = j["players"][i];
            if (b["hit"] != 0) {
                text(string(i == me ? "我方" : "对方") + "将受 " + num(b["hit"]) + "  " + str(b["kind"]),
                     886 + count * 253, 390, 19, rose, true, 242);
                count++;
            }
        }
    if (!count && !spinning) {
        string line = str(j["log"][0]);
        if (j["rolling"] != 0)
            line = cardName[j["rolling"].get<int>()] + "  ·  卡牌效果";
        else if (phase == Declare || phase == Extra)
            line = "宣告技能   " + str(j["announcement"]);
        else if (n && (phase == Roll || phase == Defense)) {
            line = string(j["roller"] == me ? "我方" : "对方") + "骰子   ·   剩余 " + num(j["rolls"]) +
                   " 次投掷";
            if (phase == Defense)
                line += "   ·   反击 " +
                        to_string(count_if(d.begin(), d.end(), [](int v) { return v <= 3; })) + " 点";
        }
        text(line, 886, 390, 18, soft, false, 510);
    }
    for (int k = 0; k < int(skills.size()); k++) {
        int idx = skills[k];
        if (over(886 + k % 3 * 173, 418 + k / 3 * 45, 164, 40)) {
            hovered = slotFor(str(moves[idx][4]));
            variant = moves[idx][4] == "reflex" ? -1 : moves[idx][5].get<int>();
        }
        if (button(str(moves[idx][1]), 886 + k % 3 * 173, 418 + k / 3 * 45, 164, 40, false, 16))
            action = idx;
    }
    if (skills.empty() && !spinning) {
        int offset = count || n ? 0 : 1;
        for (int k = 0; k < 3 && k + offset < int(j["log"].size()); k++)
            text(str(j["log"][k + offset]), 886, 448 + 31 * k, 16, soft, false, 505);
    }
    auto command = [&](int idx, float x, bool primary) {
        if (idx >= 0 && button(str(moves[idx][1]), x, 565, 248, 56, primary, 20))
            action = idx;
    };
    if (j["extra"] != 0 && !selected && button("继续选择骰子", 1150, 565, 248, 56, true))
        selected = j["extra"].get<int>();
    if (roll >= 0 && (!n || mask != (1 << n) - 1))
        command(roll, 886, true);
    else if (roll >= 0)
        text("先解锁要重投的骰子", 886, 592, 17, gold);
    else if (shield >= 0)
        command(shield, 886, true);
    else if (endEdit >= 0)
        command(endEdit, 886, true);
    command(pass, 1150, roll < 0 && shield < 0);
    if (phase == Discard && mine && pass < 0)
        text("请先出售超出的手牌", 886, 590, 19, gold);
    if (!mine && !running)
        text("等待" + str(j["players"][actor]["name"]) + "操作…", 886, 593, 20, soft);
    gradient(18, 660, 1404, 222, C(45, 33, 72), C(17, 15, 32));
    box(18, 660, 1404, 222, C::Transparent, lineColor, 2);
    auto hand = j["hand"].get<Cards>();
    handPage = min(handPage, max(0, (int(hand.size()) - 1) / 10));
    text("我的手牌", 40, 702, 22, ink, true);
    text(to_string(hand.size()) + " / 6", 40, 747, 26, hand.size() > 6 ? rose : gold, true);
    text("悬停看大图", 40, 782, 16, soft);
    text("金边可打出", 40, 804, 16, gold);
    if (hand.size() > 10) {
        if (button("<", 40, 820, 48, 38) && handPage)
            handPage--;
        if (button(">", 96, 820, 48, 38) && (handPage + 1) * 10 < int(hand.size()))
            handPage++;
    }
    for (int k = handPage * 10; k < min(int(hand.size()), handPage * 10 + 10); k++) {
        int id = hand[k], x = 178 + k % 10 * 124;
        bool playable = false;
        for (auto &m : moves)
            if (m[0] == id && str(m[1]).find("出售") != 0)
                playable = true;
        bool hot = over(x, 673 - 21 * hover[id], 117, 197 + 21 * hover[id]) && !selected && !info && !leaving;
        if (hot)
            hoverCard = id;
        hover[id] += ((hot ? 1.f : 0.f) - hover[id]) * (reduced ? 1.f : 1.f - exp(-dt * 19));
        int y = int(677 - 25 * hover[id] + (reduced ? 0 : 175 * (1 - easeOut((now - dealt[id]) / .38f))));
        box(x + 4, y + 6, 117, 189, C(4, 3, 10, 150));
        pic(card(id), x, y, 117, 189);
        box(x, y, 117, 189, C::Transparent, hot ? ink : playable ? gold : lineColor, playable || hot ? 3 : 1);
        if (hot && clicked) {
            selected = id;
            page = 0;
            chosenDie = preview = -1;
        }
    }
}

void UI::dismiss() {
    // 每次只收起最上层，保留下层列表的位置和已经提交的对局操作。
    if (leaving)
        leaving = false;
    else if (selected) {
        selected = page = 0;
        chosenDie = preview = -1;
    } else {
        info = info == 10 ? originInfo : 0;
        zoom = cardScroll = scroll = 0;
    }
    clicked = space = false;
}

void UI::modal() {
    box(0, 0, 1440, 900, C(5, 4, 15, 230));
    if (clicked && over(1260, 28, 150, 46)) {
        dismiss();
        return;
    }
    // 只计入本层实际绘制的内容，排除底层牌桌和全屏遮罩。
    checkingOutside = clicked;
    inside = false;
    modalContent();
    checkingOutside = false;
    if (clicked && !inside && action < 0) {
        dismiss();
        return;
    }
    button("返回  Esc", 1260, 28, 150, 46);
}
void UI::modalContent() {
    auto &j = link.state;
    if (leaving) {
        text("离开将结束双方的对局", 720, 380, 32, ink, true, 0, true);
        if (button("继续游戏", 495, 464, 210, 60, true))
            leaving = false;
        if (button("确认离开", 732, 464, 210, 60)) {
            link.close();
            leaving = false;
        }
        return;
    }
    if (selected) {
        pic(card(selected), 148, 65, 476, 768);
        text(cardName[selected], 680, 129, 34, ink, true);
        text("费用  " + to_string(cost[selected]) + " CP", 680, 190, 21, gold, true);
        auto &moves = j["moves"];
        vector<int> opts;
        for (int i = 0; i < int(moves.size()); i++)
            if (moves[i][0] == selected || (moves[i][0] == -4 && j["extra"] == selected))
                opts.push_back(i);
        bool picking = selected == 8 || selected == 11 || selected == 12 || selected == 13 ||
                       selected == 14 || selected == 16 || selected == 18;
        if (picking && !opts.empty() && moves[opts[0]][2] != -1) {
            dicePicker(opts);
            if (j["extra"] != 0)
                return;
        } else {
            if (opts.empty())
                text("当前无法使用，请检查阶段、费用或目标。", 680, 280, 19, soft);
            for (int k = page * 12; k < min(int(opts.size()), page * 12 + 12); k++) {
                int i = opts[k];
                if (button(str(moves[i][1]), 680 + k % 2 * 260, 240 + (k % 12) / 2 * 70, 244, 56,
                           str(moves[i][1]) == "打出")) {
                    action = i;
                    selected = page = 0;
                }
            }
            if (page && button("上一页", 680, 680, 180, 48))
                page--;
            if ((page + 1) * 12 < int(opts.size()) && button("下一页", 940, 680, 180, 48))
                page++;
        }
    } else if (info == 10) {
        skillDetail(inspect, 0, true);
    } else if (info == 1) {
        pic("main.png", 20, 22, 1400, 854);
        text(opponent ? "对方面板" : "我的面板", 64, 92, 30, opponent ? gold : teal, true);
        tiles(20, 22, 1400, 854, true);
    } else if (info == 2)
        guide();
    else if (info == 8 || info == 9)
        trayFull(info - 8);
    else if (info == 7) {
        text("对局记录   /   滚轮翻阅", 170, 72, 26, gold, true);
        for (int k = scroll; k < min(int(j["log"].size()), scroll + 17); k++)
            text(str(j["log"][k]), 170, 138 + 42 * (k - scroll), 21, ink);
    } else if (info >= 3 && info <= 6) {
        auto &b = j["players"][(info - 3) % 2];
        auto ids = b[info <= 4 ? "up" : "used"].get<Cards>();
        text(str(b["name"]) + (info <= 4 ? "的升级" : "的弃牌") + "   /   滚轮翻阅", 60, 65, 26, gold, true);
        for (int k = scroll * 5; k < min(int(ids.size()), scroll * 5 + 10); k++) {
            int x = 62 + k % 5 * 258, y = 124 + (k - scroll * 5) / 5 * 380;
            pic(card(ids[k]), x, y, 226, 364);
            if (over(x, y, 226, 364))
                hoverCard = ids[k];
            if (clicked && over(x, y, 226, 364)) {
                chosenDie = preview = -1;
                selected = ids[k];
            }
        }
    }
    if (!selected && info >= 3 && info <= 6 && hoverCard) {
        float x = mouse.x < 720 ? 864 : 142;
        box(x - 6, 89, 446, 712, bg, gold, 2);
        pic(card(hoverCard), x, 95, 434, 700);
    }
}
void UI::frame() { tick(timeline.getElapsedTime().asSeconds()); }
void UI::tick(float time) {
    dt = clamp(time - now, 0.f, .08f);
    now = time;
    screen.clear(bg);
    atmosphere();
    action = -1;
    hovered = -1;
    hoverCard = variant = 0;
    if (last != link.rev || prior.is_null() != link.state.is_null()) {
        observe();
        last = link.rev;
        mask = page = 0;
        selected = 0;
        chosenDie = preview = -1;
        if (!link.state.is_null()) {
            selected = link.state["extra"].get<int>();
            if (running || spinBits)
                mask = link.state["held"].get<int>();
        }
    }
    if (link.state.is_null()) {
        selected = scroll = page = handPage = mask = 0;
        leaving = false;
        if (info == 2) {
            bool tap = clicked;
            clicked = false;
            lobby();
            clicked = tap;
            modal();
        } else {
            info = 0;
            lobby();
        }
    } else {
        bool pop = selected || info || leaving;
        bool tap = clicked;
        bool busy = !running && !reduced && now < stopAt;
        if (pop || busy)
            clicked = false;
        table();
        feedbackLayer();
        if (!pop && !selected && !info && !leaving && link.state["phase"] != Over)
            previews();
        clicked = tap && !busy;
        if (!pop && !info && !selected && !leaving)
            phaseTip();
        if (pop)
            modal();
        else if (link.state["phase"] == Over) {
            action = -1;
            hovered = -1;
            hoverCard = variant = 0;
            selected = info = 0;
            box(0, 0, 1440, 900, C(7, 5, 19, 220));
            float arrival = reduced ? 1 : easeOut((now - phaseAt) / .44f);
            box(720 - 298 * arrival, 284, 596 * arrival, 2, gold);
            box(720 - 298 * arrival, 422, 596 * arrival, 2, gold);
            sparks(492, 351, now - phaseAt, gold, 2);
            sparks(948, 351, now - phaseAt, gold, 2);
            text(str(link.state["result"]), 720, 360, int(40 + 24 * arrival), gold, true, 0, true);
            text("第 " + num(link.state["turn"]) + " 回合", 720, 450, 24, ink, false, 0, true);
            if (button("返回大厅", 594, 535, 252, 60, true))
                link.close();
        }
        if (action >= 0)
            link.move(action, mask);
    }
    clicked = space = false;
}
void UI::key(sf::Event e) {
    if (e.type == sf::Event::TextEntered && focus && !link.online && !link.waiting) {
        auto c = e.text.unicode;
        if (c == 8 && !addr.empty())
            addr.pop_back();
        if ((c == '.' || (c >= '0' && c <= '9')) && addr.size() < 15)
            addr += char(c);
        if (c == 13)
            link.join(addr);
    }
    if (e.type == sf::Event::KeyPressed) {
        if (!focus || link.online) {
            if (e.key.code == sf::Keyboard::M)
                audio.change(0);
            if (e.key.code == sf::Keyboard::Tab && !info && !selected && !leaving && !link.state.is_null())
                switchPanel(!opponent);
        }
        if (e.key.code == sf::Keyboard::Space && running)
            space = true;
        if (info == 10 && (e.key.code == sf::Keyboard::Left || e.key.code == sf::Keyboard::Right)) {
            inspect = (inspect + (e.key.code == sf::Keyboard::Right ? 1 : 8)) % 9;
            inspectAt = now;
        }
        if (e.key.code == sf::Keyboard::F8) {
            reduced = !reduced;
            stopAt = now;
        }
        if (e.key.code == sf::Keyboard::Escape) {
            if (info || selected || leaving)
                dismiss();
            else if (link.state.is_null())
                link.close();
            else
                leaving = true;
        }
        if (e.key.control && focus && e.key.code == sf::Keyboard::A)
            addr.clear();
        if (e.key.control && focus && e.key.code == sf::Keyboard::V) {
            auto s = sf::Clipboard::getString().toAnsiString();
            if (s.size() <= 15 && s.find_first_not_of("0123456789.") == string::npos)
                addr = s;
        }
    }
    if (e.type == sf::Event::MouseWheelScrolled && info == 2 && zoom)
        cardScroll = clamp(cardScroll - int(e.mouseWheelScroll.delta * 177), 0, 1278);
    if (e.type == sf::Event::MouseWheelScrolled && info >= 8) {
        scroll = max(0, scroll + (e.mouseWheelScroll.delta < 0 ? 1 : -1));
        return;
    }
    if (e.type == sf::Event::MouseWheelScrolled && !link.state.is_null() && info >= 3 && !selected) {
        int limit =
            info == 7
                ? max(0, int(link.state["log"].size()) - 17)
                : max(0,
                      (int(link.state["players"][(info - 3) % 2][info <= 4 ? "up" : "used"].size()) + 4) / 5 -
                          2);
        scroll = clamp(scroll + (e.mouseWheelScroll.delta < 0 ? 1 : -1), 0, limit);
    }
}

void UI::dicePicker(const vector<int> &opts) {
    auto &j = link.state;
    auto &moves = j["moves"];
    const auto faces = j["dice"].get<Cards>();
    bool repeat = j["extra"] != 0;
    bool reroll = selected == 12 || selected == 16;
    text(repeat ? "02    选择第二次操作的骰子" : "01    选择要" + string(reroll ? "重投" : "修改") + "的骰子",
         680, 270, 23, ink, true);
    text(j["roller"] == j["me"] ? "我方骰子" : "对方骰子", 1192, 270, 18, soft);
    for (int d = 0; d < int(faces.size()); ++d) {
        int x = 680 + d * 126;
        bool valid = any_of(opts.begin(), opts.end(),
                            [&](int i) { return moves[i][0] == selected && moves[i][2] == d; });
        bool hot = valid && over(x, 310, 108, 108);
        if (hot && clicked) {
            chosenDie = d;
            preview = -1;
        }
        pic("dice/" + to_string(faces[d]) + ".png", x, 310, 108, 108, {}, valid ? 255 : 70);
        if (valid)
            dieGlow(x, 310, 108, chosenDie == d, hot);
        text("骰 " + to_string(d + 1), x + 54, 444, 17, chosenDie == d ? gold : soft, true, 0, true);
    }
    if (chosenDie >= 0 && chosenDie < int(faces.size())) {
        if (!reroll)
            text("骰 " + to_string(chosenDie + 1) + "    从 " + to_string(faces[chosenDie]) + " 改为", 680,
                 522, 23, gold, true);
        int pos = 0;
        for (int i : opts) {
            if (moves[i][0] != selected || moves[i][2] != chosenDie)
                continue;
            if (reroll) {
                if (button("重投第 " + to_string(chosenDie + 1) + " 颗骰子", 680, 556, 310, 66, true))
                    action = i;
            } else {
                int x = 680 + pos++ * 126;
                bool hot = over(x, 564, 108, 108);
                pic("dice/" + num(moves[i][3]) + ".png", x, 564, 108, 108);
                if (hot && clicked)
                    preview = i;
                dieGlow(x, 564, 108, preview == i, hot);
            }
        }
        if (!reroll && preview >= 0) {
            text("骰 " + to_string(chosenDie + 1) + "    " + to_string(faces[chosenDie]) + "  →  " +
                     num(moves[preview][3]),
                 680, 761, 24, gold, true);
            if (button("确认修改", 1004, 730, 282, 62, true, 22))
                action = preview;
        } else if (!reroll)
            text("点击下方骰面预览修改", 680, 757, 19, soft);
    } else
        text("请选择青色发光的骰子", 680, 522, 18, soft);
    for (int i : opts)
        if (moves[i][0] == -4 && button("结束重投", 680, 732, 240, 56))
            action = i;
    if (action >= 0) {
        selected = 0;
        chosenDie = preview = -1;
    }
}

void UI::dieGlow(float x, float y, int size, bool chosen, bool hover) {
    const auto color = chosen ? C(255, 182, 43) : C(41, 244, 234);
    const int radius = size > 100 ? 12 : 8;
    // 发光只沿边缘衰减，保留原图中央的点数和符号。
    for (int i = radius; i > 0; --i) {
        float t = 1.f - float(i - 1) / radius;
        auto glow = color;
        glow.a = sf::Uint8(t * t * (hover || chosen ? 190 : 126));
        box(x - i, y - i, size + 2 * i, size + 2 * i, C::Transparent, glow, 1);
    }
    box(x, y, size, size, C::Transparent,
        chosen  ? C(255, 231, 132)
        : hover ? ink
                : C(104, 255, 246),
        chosen ? 4 : 2);
}
