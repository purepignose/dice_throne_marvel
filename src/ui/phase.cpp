#include "ui.h"
#include <algorithm>
using namespace std;

int UI::viewing() const {
    int me = link.state["me"];
    return opponent ? 1 - me : me;
}
void UI::switchPanel(bool other) {
    if (other == opponent)
        return;
    opponent = other;
    switchedAt = now;
    previousPeek = 0;
}
void UI::soundControl(float x, float y) {
    if (button("−", x, y, 33, 32, false, 19))
        audio.change(-10);
    if (button(audio.muted ? "M 静音" : "M " + to_string(audio.level) + "%", x + 34, y, 79, 32, false, 15))
        audio.change(0);
    if (button("+", x + 114, y, 33, 32, false, 18))
        audio.change(10);
}

// 只使用客户端收到的公开信息和本人的合法操作，区分行动权与回合归属。
string UI::prompt() {
    auto &j = link.state;
    if (j.contains("reveal"))
        return j["actor"] == j["me"] ? "对方已展示卡牌，查看后请点确定。" : "等待对方确认展示的卡牌";
    if (!running && j["question"] != "")
        return j["actor"] == j["me"] ? str(j["question"]) : "等待对方完成选择";
    bool mine = j["actor"] == j["me"], active = j["active"] == j["me"];
    if (j.contains("reply") && j["reply"] != "")
        return string(mine ? (j["moves"].size() == 1 ? "点击允许结算 · " : "可先响应 · ")
                           : "等待对方响应 · ") +
               str(j["reply"]);
    int phase = j["phase"];
    auto has = [&](int group) {
        for (auto &move : j["moves"])
            if (move[0] == group)
                return true;
        return false;
    };
    if (mine && j["players"][j["me"].get<int>()]["bound"] == true && !j["spin"].get<int>())
        return "深红系带生效 · 禁止出牌，仍可使用能力或状态";
    bool canEdit = false;
    for (auto &opt : j["moves"]) {
        int id = opt[0];
        if (editsDie(heroOf(), id) && opt[2] != -1)
            canEdit = true;
    }
    bool cardReady = false;
    for (auto &move : j["moves"])
        if (move[0] > 0 && move[2] != -1)
            cardReady = true;
    bool empty = j["dice"].empty();
    if (phase == Over)
        return str(j["result"]);
    if (running)
        return mine ? "点击停骰或按空格，所有骰子同时停下。" : "对方正在摇骰，等待对方停骰。";
    if (!running && mine)
        for (auto &m:j["moves"]) if (m[0]==-1 && m[3]!=0)
            return m[3]==1 ? "点选一颗骰子重投，或直接确认。" : "点选一到两颗骰子重投，或直接确认。";
    if (j["effectRolling"] || j["rolling"] != 0 || phase == Extra) {
        if (!mine) return j["passes"] != 0 ? "你已确认，等待对方响应。" : "等待对方处理这次投骰。";
        if (j["extra"] != 0) return "继续本次改骰，完成后再确认骰面。";
        if (has(-1) && j.value("rerollChi",false)) return "点选一颗骰子花费 1 气重投，也可直接确认。";
        if (has(-1)) return j.value("singleReroll",false) ? "点选一颗骰子重投，或直接确认当前结果。"
                                                           : "点击要保留的骰子，可重投其余骰子一次。";
        if (has(-6)) return "可用「英雄行动」响应，双方确认后结算。";
        if (canEdit) return "可打出亮边牌改骰或重投，双方确认后结算。";
        if (cardReady) return "可打出亮边的瞬时牌，或确认当前骰面。";
        return j["passes"] != 0 ? "对方已确认，结束响应后按当前骰面结算。" : "确认这组骰面，再由对方响应。";
    }
    if (!mine) {
        if (j["burst"])
            return "等待对方处理动能爆发。";
        if (j["passes"] != 0)
            return "你已确认，等待对方响应。";
        switch (phase) {
        case Main:
        case After:
            return "对方正在出牌或升级，暂时无需操作。";
        case Roll:
            return "对方正在投骰或选择技能，宣告后可响应。";
        case Declare:
            return "等待对方决定是否修改骰面。";
        case Extra:
            return "等待对方确认「多面手」的额外投骰。";
        case Attack:
            return "等待对方确认攻击修正。";
        case Defense:
            return "等待对方投防御骰或确认反击。";
        case Final:
            return "等待对方确认伤害，双方确认后同时扣血。";
        case Discard:
            return "等待对方将手牌出售至 6 张。";
        }
    }
    if (mine && j["extra"] == 0 && !j["burst"] && j["rolling"] == 0) {
        if (has(13) && (phase == Declare || phase == Defense || phase == Roll || phase == Extra))
            return j["roller"] == j["me"] ? "可点「惊不惊喜」改一颗骰子，再继续操作。"
                                           : "确认前可点「惊不惊喜」修改对方的一颗骰子。";
        if (has(10) && phase == Final)
            return "扣血前可点「下次一定」选择玩家，防止最多 6 点伤害。";
    }
    if (has(-6) && !running && !j["burst"].get<bool>())
        return "点击面板上的「英雄行动」查看可用效果，或继续当前阶段。";
    if (j["extra"] != 0)
        return "这张牌还没结算完，点击「继续选择骰子」。";
    if (phase == Final && !j["burst"].get<bool>() &&
        (j["players"][0]["kind"] == "终极" || j["players"][1]["kind"] == "终极"))
        return "终极伤害不能防止，确认后立即结算。";
    if (j["burst"] && has(-6))
        return "可点击「英雄行动」用敏捷减免爆发伤害，或直接确认。";
    if (j["burst"] || phase == Final) {
        if (has(-3))
            return "可消耗战甲减伤 3 点，或保留战甲并确认。";
        if (cardReady)
            return "可打出亮边牌，双方确认后结算伤害。";
        return "核对下方伤害，确认后等待结算。";
    }
    if (phase == Declare && j["changed"])
        return active ? "双方确认改骰后，你可重选技能或继续投骰。"
                      : "双方确认改骰后，对方可重选技能或继续投骰。";
    if (j["passes"] != 0)
        return cardReady ? "对方已确认。打出亮边牌，或点「结束响应」。"
                         : "本次无需出牌，点击「结束响应」继续。";
    switch (phase) {
    case Main:
        return "可出牌、升级或卖牌换 CP，准备好后进入投掷。";
    case Roll:
        if (empty)
            return "点击「投掷五骰」开始进攻，最多投 " + num(j["rolls"]) + " 次。";
        if (has(-1))
            return has(-2) ? "点骰锁定后重投，或直接选择下方技能。" : "点击保留的骰子，再重投其余骰子。";
        if (has(-2))
            return "选择下方技能。悬停可查看效果。";
        return canEdit ? "没有可用技能，可出牌改骰或放弃进攻。" : "没有可用技能，点击「放弃进攻」继续。";
    case Declare:
        return canEdit ? "可打出亮边牌改骰，或确认当前技能。" : "确认宣告的技能，继续结算。";
    case Extra:
        return "核对额外骰面，确认后计算加伤、动能与抽牌。";
    case Attack:
        return "可使用攻击修正，确认后继续防御或结算。";
    case Defense:
        if (empty)
            return "点击「投掷防御骰」，按英雄防御能力结算。";
        if (has(-1))
            return "可锁定并重投防御骰，或确认反击。";
        return "核对防御骰，可调整后确认。";
    case After:
        return "最后一次出牌、升级或卖牌，完成后结束回合。";
    case Discard: {
        int n = int(j["hand"].size()) - 6;
        return n > 0 ? "还需出售 " + to_string(n) + " 张。点击手牌选择「出售」。"
                     : "手牌已符合上限，点击「结束回合」。";
    }
    default:
        return active ? "确认当前操作。" : "请选择响应。";
    }
}
// 骰面和来源始终留在同一区域。这里显示的是预判，不提前发放奖励。
void UI::effectPanel(const Cards &dice) {
    auto &j = link.state;
    int seat = j["roller"];
    bool mine = seat == j["me"], hot = over(886, 373, 512, 110);
    string name = j.value("effectName", string());
    if (name.empty() && j["rolling"] != 0)
        name = cardInfo(heroOf(seat), j["rolling"]).name;
    if (name.empty() && j["announcement"] != "") name = str(j["announcement"]);
    if (name.empty()) name = "效果判定";
    bool odin = name == "奥丁之力" || name == "奥丁之力 II";
    string status;
    for (const auto &[key, def] : tokens)
        if (name == def.name) { status = key; break; }
    bool source = j.contains("effectCard") || j["rolling"] != 0;
    bool ability = !source && status.empty() && j["skill"] != "" &&
                   (name == j["announcement"] || odin || name == "连锁闪电" || j["phase"] == Extra);
    if (hot) {
        if (source) {
            if (j.contains("effectCard")) publicPeek = j["effectCard"];
            else publicPeek = {{"seat", seat}, {"card", j["rolling"]}};
        } else if (ability) {
            previewSeat = j["active"];
            hovered = slotFor(str(j["skill"]));
        } else if (!status.empty() && catalog.contains(status))
            hotStatus = status;
    }
    const C accent = mine ? teal : rose;
    rawText(mine ? "我方骰子" : "对方骰子", 888, 391, 17, accent, true, 95);
    string ready = j["passes"] == 0 ? "待确认" : mine ? "我方已确认" : "对方已确认";
    rawText(ready, 1338, 391, 16, soft, false, 116, true);
    bevel(886, 413, 510, 71, 7, mixColor(theme.panel, theme.glow, hot ? .31f : .17f), theme.panel);
    box(886, 413, 4, 71, accent);
    float left = 905;
    if (!status.empty() && catalog.contains(status)) {
        pic(str(catalog[status]["icon"]), 899, 427, 44, 44);
        left = 951;
    }
    rawText(name, left, 448, 24, theme.highlight, true, odin ? 169 : 293);
    if (odin) {
        int h = count_if(dice.begin(), dice.end(), [](int n) { return n <= 3; });
        int b = count(dice.begin(), dice.end(), 6);
        int seen[] = {h, int(dice.size()) - h - b, b};
        int faces[] = {1, 4, 6};
        for (int face : dice)
            faces[face <= 3 ? 0 : face <= 5 ? 1 : 2] = face;
        for (int k = 0; k < 3; ++k) {
            float x = 1088 + 101 * k;
            bool on = seen[k] >= (k == 2 ? 1 : 2);
            pic(die(faces[k], k), x, 429, 39, 39, {}, on ? 255 : 155);
            rawText("×" + to_string(seen[k]), x + 45, 448, 20, on ? teal : soft, true, 43);
        }
    } else if (status == "evade" || status == "blind") {
        bool evade = status == "evade";
        rawText(evade ? "1–2  避免伤害" : "1–2  能力失效",1177,448,20,(dice[0]<=2)==evade?teal:rose,true,194);
    } else if (status == "break" || status == "agile") {
        bool pierce = status == "break";
        bool success = pierce ? dice[0] == 4 || dice[0] == 5 : dice[0] <= 3;
        rawText(pierce ? "4 / 5  不可防御" : "1–3  伤害减半", 1177, 448, 20, success ? teal : soft, true, 192);
    } else if (source || ability)
        glyph(Expand, 1364, 448, .84f, hot ? ink : soft);
    if (!j["log"].empty()) {
        bool preview = inspectEvent(0, 886, 495, 512, 46);
        text(str(j["log"][0]), 892, 519, 17, soft, false, preview ? 445 : 496);
    }
}
void UI::phaseHeader() {
    auto &j = link.state;
    int phase = j["phase"], me = j["me"];
    bool own = j["active"] == me, can = j["actor"] == me;
    const char *labels[] = {"主要 I", "进攻投掷", "响应", "防御投掷", "伤害结算", "主要 II", "弃牌"};
    const int stepFor[] = {0, 1, 2, 2, 2, 3, 4, 5, 6, 7};
    int step = stepFor[phase];
    C accent = can ? teal : theme.highlight;
    for (int i = 0; i < 7; i++) {
        int x = 881 + i * 75;
        bool hot = over(x, 143, 73, 33);
        C color = i == step ? accent : hot ? ink : i < step ? mixColor(theme.glow, ink, .45f) : soft;
        if (i == step) {
            slant(x-2, 143, 69, 33, 8, mixColor(accent, theme.bg, .33f));
            bevel(x-2, 143, 69, 30, 8, mixColor(accent, ink, hot ? .42f : .18f), accent);
            slant(x+6, 143, 68, 1, 0, opacityOf(ink, 155));
        } else {
            bevel(x-2,143,69,33,8,opacityOf(theme.glow,hot ? 55 : 17),opacityOf(theme.glow,hot ? 42 : 8));
            slant(x-2, 173, 69, 3, 1, hot ? ink : i < step ? theme.glow : theme.edge);
        }
        rawText(labels[i], x + 36, 159, 16, i == step ? theme.bg : color, i == step, 66, true);
    }
    string name = phaseName[phase];
    const bool effect = j["effectRolling"] || j["rolling"] != 0 || phase == Extra;
    if (effect)
        name = j.contains("effectCard") || j["rolling"] != 0 ? "卡牌骰判定" : "效果骰判定";
    else if (j.contains("reply") && j["reply"] != "")
        name = "优先响应";
    else if (j["burst"])
        name = "动能爆发";
    else if (j.value("upkeep", false))
        name = "维持阶段";
    else if (phase >= Roll && phase <= Final) {
        const char *windows[] = {"进攻", "技能响应", "额外骰", "攻击修正", "防御", "伤害结算"};
        name = string("投掷阶段 · ") + windows[phase - Roll];
    }
    text(name, 885, 205, 26, ink, true, 205);
    rawText("第 " + num(j["turn"]) + " 回合 · " + (own ? "我方" : "对方"), 1107, 205, 17, soft, true, 136);
    bevel(1269,188,131,34,9, opacityOf(accent,44),opacityOf(accent,15));
    slant(1269,188,3,34,9,opacityOf(accent,165));
    rawText(can ? "轮到你操作" : "等待对方", 1341, 205, 20, accent, true, 122, true);
    // Keep the action and timing visible. Expand instructions on demand.
    bool help = over(881,185,524,77);
    string brief;
    if (help || j.contains("reveal")) brief=prompt();
    else if (can && j["question"]!="") brief=str(j["question"]);
    else if (can && j["players"][me]["bound"]==true) brief="深红系带 · 禁止出牌";
    else if (can && j["extra"]!=0) brief="继续改骰";
    else if (effect) {
        if (running) brief=j.value("effectName", string());
        else if (can && j.value("effectReroll",false) && j["roller"]==me &&
                 any_of(j["moves"].begin(),j["moves"].end(),[](const auto &m){return m[0]==-1 && m[3]!=0;}))
            brief=prompt();
        else if (can && j.value("effectReroll", false) && j["roller"]==me)
            brief=j.value("rerollChi",false) ? "点选一颗 · 花费 1 气重投" : j.value("singleReroll",false) ? "点选一颗重投 · 也可直接确认" : "点骰锁定 · 可重投其余骰子一次";
        else if (can) brief=prompt();
        else brief=j["passes"]!=0 ? "已确认 · 等待对方响应" : "等待对方确认骰面";
    }
    else if (can && phase == Defense && j.value("defenseRerollLimit", 0))
        brief = "点选要重投的骰子，或直接确认防御";
    else if (can && phase==Roll && !running && !j["dice"].empty()) {
        bool roll=false,skill=false;
        for (auto &m:j["moves"]) {
            roll |= m[0]==-1;
            skill |= m[0]==-2;
        }
        if (roll) brief="点骰锁定";
        else if (!skill && !j["passes"].get<int>()) brief="暂无可用技能";
    }
    else if (can && phase==Discard && j["hand"].size()>6)
        brief="出售 "+to_string(j["hand"].size()-6)+" 张";
    else if (can && j["passes"]!=0) brief="对方已确认";
    if (!brief.empty()) text(brief,886,244,18,can?ink:soft,can,477);
    else {
        box(886,244,465,1,theme.edge);
        slant(886,243,62,3,1,theme.glow);
        slant(951,243,10,3,1,opacityOf(theme.glow,153));
    }
    slant(1366,230,26,28,6,help ? theme.highlight : theme.edge);
    if (!help) bevel(1367,231,24,26,6,mixColor(theme.panel,theme.glow,.12f),theme.bg);
    rawText("?",1382,244,17,help?theme.bg:soft,true,24,true);
}

void UI::phaseTip() {
    static const char *help[] = {"主要阶段 I   ·   先手首回合跳过收入。可以升级、出牌或出售手牌。",
                                 "进攻投掷   ·   停骰后可用改骰牌，再选技能。",
                                 "技能响应   ·   确认前可改进攻骰。技能另投的骰子会单独确认。",
                                 "防御投掷   ·   确认防御前可改骰，减伤牌留到伤害结算。",
                                 "伤害结算   ·   仍属投掷阶段。先用减伤牌，再确认扣血。",
                                 "主要阶段 II   ·   再次出牌、升级或出售卡牌，之后结束回合。",
                                 "弃牌   ·   超过六张时需卖牌，每张换一点 CP。符合上限自动跳过。"};
    for (int i = 0; i < 7; i++)
        if (over(881 + 75 * i, 143, 73, 33)) {
            box(868, 178, 552, 57, theme.bg, theme.highlight, 1);
            text(help[i], 881, 206, 17, ink, false, 526);
        }
}
