void UI::impactPreview(const json &m, float x, float y, float width) {
    if (m.size() < 5 || !m[4].contains("forecast")) return;
    const auto &rows = m[4]["forecast"];
    int cols = min(3, int(rows.size()));
    if (!cols) return;
    float w = width / cols;
    int i = 0;
    for (auto &r : rows) {
        float left = x + i % cols * w, top = y + i / cols * 60;
        if (top > 720 && i > 0) break;
        ++i;
        string key = str(r[1]);
        bool icon = catalog.contains(key), damage = key == "hit" || key == "chance";
        bool mine = r[0] == link.state["me"];
        C accent = damage ? teal : icon ? theme.glow : theme.highlight;
        box(left, top, w - 6, 55, theme.panel, theme.edge, 1);
        box(left, top, 4, 55, accent);
        if (icon) {
            pic(str(catalog[key]["icon"]), left + 11, top + 6, 43, 43);
            if (over(left, top, w - 6, 55)) hotStatus = key;
        }
        float start = left + (icon ? 62 : 14);
        string title = icon ? str(catalog[key]["name"]) : damage ? "预计受伤" : "CP";
        if (key == "chance") title = "成功时受伤";
        rawText(string(mine ? "我方  " : "对方  ") + title, start, top + 15, 15, soft, true, left + w - start - 12);
        string after = num(r[3]);
        if (key == "cpRange" && r[3] != r[4]) after += "～" + num(r[4]);
        rawText(num(r[2]) + "  →  " + after, start, top + 38, 22, ink, true, left + w - start - 12);
        if (damage && r[2] != r[3])
            rawText("−" + to_string(r[2].get<int>() - r[3].get<int>()), left + w - 50, top + 36, 20, teal, true);
    }
}

void UI::journal() {
    publicPeek=nullptr;
    auto &j = link.state;
    auto &log = j["log"];
    bool meta = j.contains("history") && j["history"].size() == log.size();
    int end = min(int(log.size()), scroll + 12), focusRow = -1;
    const C paper = mixColor(theme.bg,theme.panel,.48f);
    // Leave the existing page controls above the table unobstructed.
    slant(112,83,1216,36,0,paper);
    slant(112,117,1216,2,0,theme.edge);
    slant(96,38,6,34,10,theme.highlight);
    slant(86,38,3,34,10,theme.glow);
    rawText("对局记录", 122, 56, 31, ink, true);
    rawText("最新在上    /    滚轮翻阅", 283, 60, 17, soft);
    if (j.contains("intel")) {
        string data = "侦察手牌  ";
        for (int id : j["intel"].get<Cards>()) data += cardInfo(heroOf(1 - j["me"].get<int>()), id).name + "   ";
        text(data, 122, 99, 17, teal, true, 1170);
    } else {
        rawText("回合", 131, 102, 16, soft, true);
        rawText("阶段", 216, 102, 16, soft, true);
        rawText("类型", 404, 102, 16, soft, true, 72, true);
        rawText("事件", 470, 102, 16, soft, true);
    }
    for (int k = scroll; k < end; ++k) {
        if (!meta || j["history"][k].size() < 4 || !j["history"][k][3].contains("before")) continue;
        if (focusRow < 0 || k == pinned) focusRow = k;
        if (over(112, 122 + (k - scroll) * 49, 1216, 46)) {
            focusRow = k;
            if (clicked) pinned = k;
            break;
        }
    }
    for (int k = scroll; k < end; ++k) {
        float y = 122 + (k - scroll) * 49;
        string line = str(log[k]);
        bool hit = meta && j["history"][k].size() > 3 && j["history"][k][3].contains("before");
        auto has = [&](string term) { return line.find(term) != string::npos; };
        string tag = hit ? "结算" : has("展示") ? "展示" : has("宣告") ? "技能" : has("打出") || has("施放") || has("准备 ") ? "出牌" :
                     has("出售") || has("收入") ? "资源" : has("获得") || has("消耗") ? "状态" :
                     has("投掷") || has("掷出") || has("骰") ? "投骰" : has("伤害") ? "攻击" : "流程";
        C tint = hit ? rose : tag == "技能" || tag == "攻击" ? theme.highlight :
                 tag == "出牌" || tag == "展示" || tag == "状态" || tag == "资源" ? teal : soft;
        C row = k == focusRow ? mixColor(theme.panel,tint,.18f)
                              : mixColor(paper,theme.panel,k%2 ? .76f : .26f);
        box(112, y, 1216, 46, row);
        if (k == focusRow) {
            halftone(1054,y,274,46,36,false,true);
            slant(1318,y,10,46,0,opacityOf(tint,105));
        }
        box(112, y, k == focusRow ? 5 : 2, 46, tint);
        if (meta) {
            auto &r = j["history"][k];
            rawText("T " + num(r[0]), 131, y + 23, 17, r[2] == j["me"] ? teal : rose, true);
            rawText(r[1] == -1 ? "维持阶段" : phaseName[r[1].get<int>()], 216, y + 23, 16, soft, true, 134);
        }
        bevel(364,y+8,73,30,8, mixColor(row,tint,.23f), mixColor(row,tint,.11f));
        rawText(tag, 404, y + 23, 16, tint, true, 72, true);
        for (int i : {0, 1}) {
            string who = str(j["players"][i]["name"]);
            if (!who.empty() && line.find(who) == 0)
                line.replace(0, who.size(), i == j["me"] ? "我方  " : "对方  ");
        }
        bool inspectable = meta && !hit && inspectEvent(k,112,y,1216,46);
        text(line, 470, y + 23, 20, ink, hit || tag == "技能" || tag == "出牌" || tag == "展示",
             hit ? 608 : inspectable ? 782 : 790);
        if (hit) {
            auto &d = j["history"][k][3];
            rawText("HP   " + num(d["before"]) + " → " + num(d["after"]), 1102, y + 23, 19,
                    d["before"] > d["after"] ? rose : teal, true);
        }
    }
    box(112, 732, 1216, 113, theme.panel, theme.edge, 1);
    gradient(113,733,1214,111,mixColor(theme.panel,theme.glow,.1f),paper);
    halftone(1024,734,303,110,38,false,true);
    slant(112,732,189,3,2,theme.highlight);
    rawText("伤害明细", 135, 762, 21, theme.highlight, true);
    rawText("悬停查看  ·  点击固定", 262, 762, 16, soft);
    if (focusRow >= 0) {
        auto &d = j["history"][focusRow][3];
        rawText(d["seat"] == j["me"] ? "我方受击" : "对方受击", 1195, 762, 18, rose, true);
        text(str(d["detail"]), 135, 808, 23, ink, true, 1168);
    } else rawText("本页还没有伤害结算", 135, 808, 19, soft);
    if (!publicPeek.empty()) eventPreview(true);
}
