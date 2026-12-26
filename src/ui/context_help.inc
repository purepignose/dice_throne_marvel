// Resolve the longest status name at each position. The original action text
// stays intact for the rules engine, replays and network clients.
void UI::text(string s, float x, float y, int size, C color, bool strong, float width, bool centered) {
    vector<string> marks;
    vector<size_t> offsets;
    if (size >= 15 && link.state.contains("heroes") && s.size() >= 6) {
        for (size_t pos = 0; pos < s.size();) {
            const pair<string, string> *found = nullptr;
            size_t best = string::npos;
            for (const auto &entry : statusNames) {
                size_t at = s.find(entry.first, pos);
                if (at < best) {
                    best = at;
                    found = &entry;
                }
            }
            if (!found)
                break;
            pos = best + found->first.size();
            if ((found->second == "stealth" && s.compare(best, 12, "隐形突袭") == 0) ||
                (found->second == "combo" && best >= 3 && s.compare(best - 3, 3, "连") == 0) ||
                (found->second == "light" && s.compare(best, 12, "光辉闪耀") == 0))
                continue;
            if (find(marks.begin(), marks.end(), found->second) == marks.end()) {
                marks.push_back(found->second);
                offsets.push_back(best);
            }
        }
    }
    if (marks.empty()) {
        rawText(s, x, y, size, color, strong, width, centered);
        return;
    }
    sf::Text label(sf::String::fromUtf8(s.begin(), s.end()), strong ? bold : regular, size);
    float natural = label.getLocalBounds().width;
    float icon = min(36.f, size * 1.32f);
    if (width > 0)
        icon = min(icon, width * .38f / marks.size());
    float icons = (icon + 5) * marks.size();
    float w = width > 0 ? min(natural, max(1.f, width - icons)) : natural;
    float left = centered ? x - (w + icons) / 2 : x;
    if (hotButton || over(left, y - icon / 2, w + icons, icon))
        hotStatus = marks.back();
    if (marks.size() > 1 && natural > 0) {
        offsets.push_back(s.size());
        float scale = w / natural;
        for (size_t i = 0; i < offsets.size(); ++i) {
            size_t start = i ? offsets[i - 1] : 0;
            auto part = s.substr(start, offsets[i] - start);
            if (part.empty()) continue;
            sf::Text run(sf::String::fromUtf8(part.begin(), part.end()), strong ? bold : regular, size);
            float runWidth = run.getLocalBounds().width * scale;
            if (i) {
                auto &id = marks[i - 1];
                if (over(left, y - icon / 2, icon + 5 + runWidth, icon))
                    hotStatus = id;
                pic(str(catalog[id]["icon"]), left, y - icon / 2, icon, icon, {}, color.a);
                left += icon + 5;
            }
            rawText(part, left, y, size, color, strong, runWidth);
            left += runWidth;
        }
        return;
    }
    for (auto &id : marks) {
        pic(str(catalog[id]["icon"]), left, y - icon / 2, icon, icon, {}, color.a);
        if (over(left, y - icon / 2, icon, icon))
            hotStatus = id;
        left += icon + 5;
    }
    rawText(s, left, y, size, color, strong, w);
}

void UI::statusHint() {
    const auto &def = catalog.at(hotStatus);
    auto &j = link.state;
    int me = j["me"];
    string counts;
    for (int seat : {me, 1 - me})
        for (auto &item : j["players"][seat]["tray"])
            if (item["id"] == hotStatus)
                counts += string(seat == me ? "我方 " : "对方 ") + num(item["count"]) +
                          (item["max"] > 0 ? " / " + num(item["max"]) : "") + "    ";
    if (selected == 1 || selected == 2 || selected == 4 || selected == 7) {
        int k = 0;
        for (auto &m : j["moves"]) {
            if (m[0] != selected || m[2] == -1) continue;
            int pos = k++;
            if (pos / 12 != page || !over(680 + pos % 2 * 330, 240 + pos % 12 / 2 * 70, 316, 59) ||
                m.size() < 5 || !m[4].contains("forecast")) continue;
            string summary;
            for (auto &r : m[4]["forecast"])
                if (r[1] == hotStatus || r[1] == "cp")
                    summary += string(r[0] == me ? "我方 " : "对方 ") + (r[1] == "cp" ? "CP " : "") +
                               num(r[2]) + " → " + num(r[3]) + "    ";
            if (!summary.empty()) counts = summary;
        }
    }
    auto desc = str(def["description"]);
    auto u = sf::String::fromUtf8(desc.begin(), desc.end());
    int rows = (int(u.getSize()) + 23) / 24;
    float height = 116 + rows * 28;
    float x = clamp(mouse.x - 240, 22.f, 914.f);
    float y = mouse.y + height + 54 < 900 ? mouse.y + 35 : mouse.y - height - 35;
    if (selected && !editsDie(heroOf(),selected) && mouse.y >= 230 && mouse.y <= 380)
        y = min(470.f, 735.f - height);
    if (selected == 1 || selected == 2 || selected == 4 || selected == 7) {
        int targets = 0;
        for (const auto &m : j["moves"])
            if (m[0] == selected && m[2] != -1)
                ++targets;
        int rows = (clamp(targets - page * 12, 0, 12) + 1) / 2;
        x = 680;
        y = 252 + 70 * rows;
        if (y + height > 740) {
            x = 133;
            y = 366;
        }
    }
    box(x + 6, y + 8, 504, height, C(0, 0, 0, 165));
    gradient(x, y, 504, height, mixColor(theme.panel, theme.glow, .16f), theme.bg);
    box(x, y, 504, height, C::Transparent, theme.highlight, 2);
    pic(str(def["icon"]), x + 18, y + 14, 66, 66);
    rawText(str(def["name"]), x + 101, y + 32, 24, theme.highlight, true, 380);
    if (counts.empty()) {
        int cap = def.value("max", 0);
        if (tokens.count(hotStatus))
            cap = tokens.at(hotStatus).cap;
        counts = cap > 0 ? "叠加上限  " + to_string(cap) : "状态效果";
    }
    rawText(counts, x + 101, y + 65, 17, teal, true, 380);
    box(x + 20, y + 91, 464, 1, theme.edge);
    for (int row = 0; row < rows; ++row) {
        auto bytes = u.substring(row * 24, 24).toUtf8();
        rawText(string(bytes.begin(), bytes.end()), x + 21, y + 116 + row * 28, 19, ink, false, 462);
    }
}

bool UI::targetButton(const json &move, float x, float y) {
    int seat = move[2], key = move[3];
    auto &j = link.state;
    bool own = seat == j["me"], all = move[0] == 2;
    bool hot = over(x, y, 316, 59);
    C accent = own ? teal : rose;
    box(x, y, 316, 59, mixColor(theme.panel, accent, hot ? .22f : .07f),
        hot ? theme.highlight : theme.edge, hot ? 2 : 1);
    box(x, y, 4, 59, accent);
    rawText(own ? "我方" : "对方", x + 14, y + 30, 17, accent, true);
    if (all) {
        vector<string> ids;
        for (auto &item : j["players"][seat]["tray"]) {
            string id = str(item["id"]);
            if (id == suit || id == energy || (tokens.count(id) && tokens.at(id).removable))
                ids.push_back(id);
        }
        rawText("全部", x + 60, y + 30, 17, ink, true);
        float step = min(42.f, 202.f / max(1, int(ids.size())));
        for (int k = 0; k < int(ids.size()); ++k) {
            float left = x + 103 + k * step;
            pic(str(catalog[ids[k]]["icon"]), left, y + (60 - step) / 2, step, step);
            if (over(left, y, step, 59))
                hotStatus = ids[k];
        }
    } else {
        string id = key >= 2000 ? "trick" : key >= 1000 ? "seal" : key == 0 ? energy : key == 1 ? suit :
                    key - 2 < int(tokens.size()) && key >= 2 ? next(tokens.begin(), key - 2)->first : "";
        if (!catalog.contains(id))
            return false;
        pic(str(catalog[id]["icon"]), x + 59, y + 7, 45, 45);
        string title = str(catalog[id]["name"]);
        string note;
        if (key >= 2000)
            note = key - 2000 == j["me"] ? "来源 · 我方" : "来源 · 对方";
        else if (key >= 1000) {
            string s = str(move[1]);
            auto at = s.find("解封 ");
            note = at == string::npos ? s : s.substr(at + string("解封 ").size());
        }
        rawText(title, x + 114, y + (note.empty() ? 30 : 19), 19, ink, true, 151);
        if (!note.empty())
            rawText(note, x + 114, y + 43, 15, soft, false, 190);
        for (auto &item : j["players"][seat]["tray"])
            if (item["id"] == id)
                rawText("×" + num(item["count"]), x + 274, y + 21, 17, accent, true, 38);
        if (hot) {
            if (key >= 1000 && key < 2000 && move.size() > 4 && mouse.x >= x + 108)
                choicePreview(move);
            else
                hotStatus = id;
        }
    }
    return hot && clicked;
}

// Only preview cards named in the local player's visible options.
int UI::namedCard(const string &title) const {
    int h = heroOf();
    int lastCard = h == Panther ? 33 : 18 + int(kits[h].cards.size());
    for (int k = 1; k <= lastCard; ++k) {
        string name = cardInfo(h, k).name;
        if (title == name || title == "弃置 " + name || title == "准备 " + name ||
            title == name + " · 放顶" || title == name + " · 放底" ||
            title == "隐蔽行动 · 放置 " + name || title == "飞掷 · 弃 " + name ||
            title == "召回 · 弃 " + name)
            return k;
    }
    return 0;
}

bool UI::hasChoicePanel() const {
    auto &j = link.state;
    if (j["effectRolling"]) return false;
    for (const auto &move : j["moves"]) {
        if (move[0] != -7 && move[0] != -6) continue;
        if (j["question"] == "封印 · 选择敌方进攻能力")
            return move.size() > 4 && move[4].contains("skill");
        if (namedCard(str(move[1]))) return true;
    }
    return false;
}

void UI::choicePreview(const json &move) {
    int seat = link.state["me"];
    string title = str(move[1]);
    int slot = -1, id = 0;
    if (move.size() > 4 && move[4].contains("skill")) {
        seat = move[4]["seat"];
        slot = slotFor(str(move[4]["skill"]));
    } else {
        id = namedCard(title);
        if (id) title = cardInfo(heroOf(), id).name;
    }
    if (id == 0 && (slot < 0 || slot > 7))
        return;
    hotStatus.clear();
    float x = selected ? 198 : mouse.x < 720 ? 817 : 223;
    box(x + 6, 145, 400, 646, C(0, 0, 0, 164));
    box(x, 137, 400, 646, theme.bg, theme.highlight, 2);
    if (id) {
        rawText(title, x + 200, 170, 23, theme.highlight, true, 366, true);
        pic(card(id, seat), x + 22, 193, 356, 574);
    } else {
        bool advanced = upgradedFor(slot, seat);
        rawText(title, x + 200, 170, 21, theme.highlight, true, 368, true);
        skillImage(slot, x + 22, 193, 356, 574, advanced, seat);
    }
}

void UI::visualChoices(const vector<int> &ids) {
    auto &j = link.state;
    auto &moves = j["moves"];
    int first = page * 12, end = min(int(ids.size()), first + 12);
    int focus = first;
    if (first >= end) return;
    bool seal = j["question"] == "封印 · 选择敌方进攻能力";
    text(j["question"] == "" ? "英雄行动" : str(j["question"]), 275, 164, 27, theme.highlight, true, 550);
    rawText(seal ? "悬停查看对方的技能牌面，点击后立即封印。" : "悬停预览卡牌，点击选项确认。", 275, 207, 18, soft);
    for (int k = first; k < end; k++) {
        int idx = ids[k];
        float x = 274 + (k % 2) * 282, y = 247 + (k % 12) / 2 * 70;
        bool hot = over(x, y, 267, 56);
        if (hot) focus = k;
        if (button(str(moves[idx][1]), x, y, 267, 56, hot, 20)) {
            action = idx;
            info = page = 0;
            return;
        }
    }
    const auto &option = moves[ids[focus]];
    if (!seal) {
        int id = namedCard(str(option[1]));
        box(854, 140, 330, 611, theme.bg, theme.edge, 2);
        if (id) {
            auto def = cardInfo(heroOf(), id);
            text(def.name, 1019, 173, 23, theme.highlight, true, 306, true);
            rawText(cardGuide(heroOf(), id).timing, 1019, 214, 17, teal, true, 300, true);
            pic(card(id), 867, 246, 304, 486);
        } else {
            rawText("悬停在卡牌选项上查看牌面", 1019, 432, 19, soft, true, 298, true);
        }
    } else {
        int seat = option[4]["seat"];
        int slot = slotFor(str(option[4]["skill"]));
        if (slot >= 0 && slot <= 7) {
            bool advanced = upgradedFor(slot, seat);
            box(854, 140, 330, 611, theme.bg, theme.edge, 2);
            rawText(heroName[heroOf(seat)] + (advanced ? "  /  已升级" : "  /  基础技能"),
                    1019, 175, 18, teal, true, 303, true);
            rawText(str(option[1]), 1019, 214, 24, theme.highlight, true, 301, true);
            skillImage(slot, 867, 246, 304, 486, advanced, seat);
        }
    }
    if (page && button("上一页", 274, 700, 150, 48)) --page;
    if (end < int(ids.size()) && button("下一页", 671, 700, 150, 48)) ++page;
}
