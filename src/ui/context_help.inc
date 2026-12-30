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
            if (found->second == "chi" && best >= 3 && s.compare(best - 3, 3, "大") == 0) continue;
            if (found->second == "shadow" &&
                (s.compare(best, 9, "暗影步") == 0 || s.compare(best, 9, "暗影贼") == 0 || s.compare(best, 9, "暗影币") == 0 ||
                 s.compare(best, 12, "暗影操控") == 0 || s.compare(best, 12, "暗影之舞") == 0 ||
                 s.compare(best, 12, "暗影防御") == 0 || s.compare(best, 12, "暗影刺杀") == 0))
                continue;
            if (found->second == "target" && (s.find("骰锁定") != string::npos || s.find("已锁定") != string::npos ||
                s.find("锁定骰") != string::npos ||
                s.find("锁定并") != string::npos || s.find("锁定后") != string::npos ||
                s.find("锁定的骰") != string::npos || s.find("锁定重投") != string::npos)) continue;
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
    // Keep the enlarged card readable while comparing its costs. The icon
    // itself still opens the status details, just like the tray does.
    if (!(hotButton && info == 11 && pickedCard >= 0) &&
        (hotButton || over(left, y - icon / 2, w + icons, icon)))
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
            if (item["id"] == hotStatus) {
                int owner = item.value("owner", -1);
                if (owner >= 0) {
                    if (hotOwner < 0 || owner == hotOwner)
                        counts += string(owner == me ? "我方" : "对方") + "的锤 · " +
                                  (owner == seat ? "在手" : "已飞掷") + "    ";
                } else if(item.contains("used")){
                    counts+=string(seat==me?"我方":"对方")+(item["used"]?" · 本回合已用    ":" · 本回合未用    ");
                } else
                    counts += string(seat == me ? "我方 " : "对方 ") + num(item["count"]) +
                              (item["max"] > 0 ? " / " + num(item["max"]) : "") +
                              (item.contains("ready") ? " · 可加伤 "+num(item["ready"]) : "") + "    ";
            }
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
        string id = move.size() > 4 && move[4].contains("targetStatus")
                        ? str(move[4]["targetStatus"]) : statusTarget(key);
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

bool UI::hasSealPanel() const {
    const auto &j = link.state;
    if (j["question"] != "封印 · 选择敌方进攻能力") return false;
    for (const auto &m : j["moves"])
        if (m[0] == -7) return m.size() > 4 && m[4].contains("skill");
    return false;
}

void UI::choicePreview(const json &move) {
    int seat = link.state["me"];
    string title = str(move[1]);
    int slot = -1, id = 0;
    if (move.size() > 4 && move[4].contains("skill")) {
        seat = move[4]["seat"];
        slot = slotFor(str(move[4]["skill"]));
        if (move[4].contains("targetFace")) title = title.substr(0, title.find(" · "));
    } else {
        id = move.size()>4 && move[4].contains("card") ? move[4]["card"].get<int>() : namedCard(title);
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

void UI::sealChoices(const vector<int> &ids) {
    auto &j = link.state;
    auto &moves = j["moves"];
    int first = page * 12, end = min(int(ids.size()), first + 12);
    int focus = first;
    if (first >= end) return;
    text(j["question"] == "" ? "英雄行动" : str(j["question"]), 275, 164, 27, theme.highlight, true, 550);

    for (int k = first; k < end; k++) {
        int idx = ids[k];
        float x = 274 + (k % 2) * 282, y = 247 + (k % 12) / 2 * 70;
        bool hot = over(x, y, 267, 56);
        if (hot) focus = k;
        if (button(choiceLabel(idx), x, y, 267, 56, hot, 20)) {
            choiceSelected(idx);
            return;
        }
    }
    const auto &option = moves[ids[focus]];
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
    if (page && button("上一页", 274, 700, 150, 48)) --page;
    if (end < int(ids.size()) && button("下一页", 671, 700, 150, 48)) ++page;
}

void UI::choiceHelp(const json &m,float top,float bottom) {
    auto &j=link.state;
    string q=str(j["question"]), label=str(m[1]);
    float x=268, width=906;
    if (bottom-top<62) return;
    auto starts=[&](const string &name){return q.rfind(name,0)==0;};
    string help, key;
    if (starts("收入 · 是否花费预感")) {
        key="foresight";
        help=label=="正常抽牌" ? "抽 1 张，保留预感。"
            : label.find("抽三")!=string::npos ? "花 3 枚预感抽 3 张，留 2 张，另 1 张放回牌顶或牌底。"
                                          : "花 1 枚预感抽 2 张，留 1 张，另 1 张放回牌顶或牌底。";
    } else if (starts("预感 · 归还")) {
        key="foresight";
        help=label.find("放顶")!=string::npos ? "放在牌库顶，下次抽牌时优先抽到。" : "放在牌库底，其余新牌留在手中。";
    } else if (starts("隐蔽行动 · 是否公开")) {
        key="covert";
        help=label.rfind("展示",0)==0 ? "对方确认牌顶后，检索并展示 1 张升级牌。" : "不向对方展示，自己决定这些牌放回牌顶的顺序。";
    } else if (starts("阻止对方获得")) {
        help=label=="允许获得" ? "保留手牌，允许对方获得该状态。" : "弃置这张牌，阻止对方获得该状态。不会发动卡牌效果。";
    } else if (starts("对方准备花费")) {
        help=label=="允许结算" ? "对方消耗这枚状态，结算防护。" : "在防护生效前先移除这枚状态，对方重新选择。";
    } else if (starts("瓦尔托尔之汽") || starts("墨菲斯之雾 · 治疗")) {
        help=label+"恢复 "+(starts("瓦尔托尔之汽")?"1":"3")+" 点生命，最多恢复至生命上限。";
    } else if (starts("智谋过人")) {
        key="trick";
        help="移除该来源的标记。掷出 6 时持有者获得 4 CP，否则由标记的原主人选择效果。";
    } else if (starts("维护 · 诡计多端")) {
        key="trick";
        help="掷出 1 失去 1 CP，6 获得 2 CP，2–5 由标记原主人选择效果。";
    } else if (starts("诡计多端 · 为")) {
        key="trick";
        help=q.substr(string("诡计多端 · 为").size());
        help=help.substr(0,help.rfind("选择"))+"  ·  "+label;
    } else if (starts("光束已满")) {
        key="beam";
        help=label=="保留现有光束" ? "保留现有光束，放弃溢出的那枚。" : "先消耗旧光束，投两颗骰子选一颗加伤，再补充光束。";
    } else if (starts("连锁闪电"))
        help="先造成 "+to_string(upgradedFor(1,j["me"])?3:2)+" 点独立伤害，再按所选两颗骰子的点数之和发动攻击。";
    else if (starts("奥丁之力")) help=label=="重投"?"重新投掷全部效果骰，使用新结果。":"保留本次骰面，立即结算。";
    else if (starts("操控概率")) help=label=="确认骰面"?"按当前骰面结算，保留操控概率。":"消耗 1 枚操控概率，将这颗偶数骰改为相邻点数。";
    else if (starts("妙尔尼尔") && label=="结束移动") help="放弃剩余移动次数，继续结算技能。";
    else if (starts("隐形 · 是否发动")) help=label=="保留隐形"?"跳过防御，保留隐形。":"消耗 1 枚隐形，对本次不可防御攻击发动防御。";
    else if (starts("宇宙光束 · 选择")) help="按所选骰子的点数结算，另一颗骰子不生效。";
    else if (starts("定时炸弹")) {
        key=starts("定时炸弹 01")?"bomb1":"bomb2";
        help=key=="bomb1"?"掷出 6 拆除炸弹，其他结果受到 4 点独立伤害。":"掷出 6 拆除炸弹，其他结果翻到 01 面。";
    }
    else if (starts("独立伤害") || starts("维持阶段 · 防护")) {
        if (label.rfind("承受",0)==0) help="保留防护资源，接受当前伤害。";
    }
    if (key.empty()) {
        for (const auto &entry:statusNames)
            if(label.find(entry.first)!=string::npos) {key=entry.second;break;}
        if (key.empty())
            for (const auto &entry:statusNames)
                if(q.find(entry.first)!=string::npos) {key=entry.second;break;}
    }
    if(help.empty() && catalog.contains(key)) help=str(catalog[key]["description"]);
    if(help.empty()) return;
    hotStatus.clear();
    bool icon=catalog.contains(key);
    float start=x+(icon?84:18), room=width-(start-x)-16;
    auto chars=sf::String::fromUtf8(help.begin(),help.end());
    int cols=int(room/19), n=(int(chars.getSize())+cols-1)/cols;
    if (n*26+24>bottom-top) {cols=chars.getSize();n=1;}
    float height=max(62,24+n*26);
    box(x,top,width,height,theme.bg,theme.edge,1);
    if(icon) pic(str(catalog[key]["icon"]),x+13,top+height/2-25,50,50);
    for(int i=0;i<n;i++) {
        auto bytes=chars.substring(i*cols,cols).toUtf8();
        rawText(string(bytes.begin(),bytes.end()),start,top+height/2+(i-(n-1)*.5f)*26,19,ink,false,room);
    }
}
