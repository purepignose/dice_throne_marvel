// One visible card may have several legal moves (deck position, resources spent).
// Keep the original move indices. Hovering and picking a card never sends a move.
UI::CardMenu UI::cardMenu(const Cards &ids) const {
    CardMenu menu;
    const auto &j = link.state;
    if (j["effectRolling"] || j["question"] == "选择防御能力" || hasSealPanel()) return menu;
    menu.reveal = j.contains("choiceCards") && !j["choiceCards"].empty();
    if (menu.reveal)
        for (int id : j["choiceCards"].get<Cards>()) menu.tiles.push_back({id, {}});
    for (int i : ids) {
        const auto &m = j["moves"][i];
        int id = 0;
        if (!menu.reveal && !(m.size() > 4 && m[4].contains("skill"))) {
            // Older hosts only sent the text of a visible choice.
            id = m.size() > 4 && m[4].contains("card") ? m[4]["card"].get<int>() : namedCard(str(m[1]));
        }
        if (!id) {
            menu.other.push_back(i);
            continue;
        }
        auto it = find_if(menu.tiles.begin(), menu.tiles.end(), [=](const CardTile &t) { return t.id == id; });
        if (it == menu.tiles.end()) menu.tiles.push_back({id, {i}});
        else it->moves.push_back(i);
    }
    return menu;
}

sf::FloatRect UI::CardMenu::tileRect(int index) const {
    int n = min(10, int(tiles.size()) - index / 10 * 10);
    int rows = n > 5 ? 2 : 1, cols = (n + rows - 1) / rows;
    int row = index % 10 / cols, count = min(cols, n - row * cols);
    float height = other.empty() ? 484.f : 414.f;
    float w = floor(min({216.f, (730.f - 18 * cols) / cols, (height - (rows - 1) * 22) / rows / 1.613f}));
    float h = round(w * 1.613f);
    float cx = 534 + (index % 10 % cols - (count - 1) * .5f) * (w + 18);
    float cy = 211 + height * .5f + (row - (rows - 1) * .5f) * (h + 22);
    return {round(cx - w * .5f), round(cy - h * .5f), w, h};
}
sf::FloatRect UI::CardMenu::otherRect(int index) const {
    int count = min(3, int(other.size()) - index / 3 * 3);
    float w = min(334.f, ((other.size() > 3 ? 616.f : 726.f) / count) - 12);
    return {534 + (index % 3 - (count - 1) * .5f) * (w + 12) - w / 2, 642, w, 48};
}
sf::FloatRect UI::CardMenu::confirmRect(int index, int count) {
    float step = 338.f / count;
    return {946 + index * step, 724, step - 12, 58};
}

void UI::choiceTick(float x, float y) {
    slant(x - 16, y - 16, 31, 32, 6, theme.bg);
    slant(x - 14, y - 14, 27, 28, 5, C(255, 206, 82));
    line(x - 7, y, x - 2, y + 5, 3.5f, theme.bg);
    line(x - 3, y + 5, x + 8, y - 6, 3.5f, theme.bg);
}

void UI::pickCard(const CardMenu &menu) {
    const auto &j = link.state;
    const auto &moves = j["moves"];
    const int hero = heroOf(), total = menu.tiles.size();
    const C gold(255, 206, 82);
    auto verb = [&](int i) {
        const auto &m = moves[i];
        if (m.size() > 4 && m[4].contains("cardAction")) return str(m[4]["cardAction"]);
        // Keep older rooms playable without relying on the order of duplicate options.
        string s = str(m[1]);
        if (s.find(" · 放顶") != string::npos) return string("放回牌顶");
        if (s.find(" · 放底") != string::npos) return string("放回牌底");
        if (s.find("飞掷 · 弃 ") == 0) return string("弃牌飞掷");
        if (s.find("召回 · 弃 ") == 0) return string("弃牌召回");
        int id = namedCard(s);
        return id && s == cardInfo(hero, id).name ? string("确认选择") : s;
    };
    string title = str(j["question"]);
    string primary = menu.reveal ? "" : verb(menu.tiles.front().moves.front());
    bool hammer = primary == "弃牌飞掷" || primary == "弃牌召回";
    if (title.empty()) title = hero == Widow ? "隐蔽行动 · 放置升级牌" : "英雄行动";

    dialogPlate(136, 88, 1168, 724);
    box(921, 103, 366, 689, opacityOf(theme.bg, 172));
    box(921, 103, 2, 689, theme.edge);
    box(178, 193, 712, 1, theme.edge);
    box(178, 706, 712, 1, theme.edge);
    if (hammer) {
        token({{"id", "hammer"}}, 180, 118, 58);
        bool recall = primary == "弃牌召回";
        rawText(recall ? "召回妙尔尼尔" : "飞掷妙尔尼尔", 254, 132, 30, theme.highlight, true);
        text(recall ? "弃 1 张手牌，获得 1 枚驭电" : "弃 1 张手牌，造成 1 点独立伤害",
             254, 171, 19, ink, false, 430);
    } else {
        text(title, 181, 149, 28, theme.highlight, true, total > 10 ? 500 : 686);
    }

    bool discard = hammer || primary == "弃牌阻止";
    if (discard && total <= 10) {
        int held = total;
        glyph(Hand, 776, 149, 1.32f, theme.highlight);
        rawText(to_string(held) + " → " + to_string(held - 1), 810, 149, 21, ink, true, 80);
    }

    const int lastPage = (total - 1) / 10;
    int turnPage = page + cardWheel;
    cardWheel = 0;
    if (lastPage) {
        if (page && button("<", 714, 126, 46, 44)) --turnPage;
        rawText(to_string(page + 1) + " / " + to_string(lastPage + 1), 800, 148, 19, ink, true, 76, true);
        if (page < lastPage && button(">", 844, 126, 46, 44)) ++turnPage;
    }
    page = clamp(turnPage, 0, lastPage);
    int start = page * 10, end = min(start + 10, total);
    if (pickedCard < start || pickedCard >= end) pickedCard = -1;
    int hot = -1;
    for (int k = start; k < end; ++k) {
        auto r = menu.tileRect(k);
        if (!over(r.left - 4, r.top - 10, r.width + 8, r.height + 14)) continue;
        hot = k;
        if (clicked) pickedCard = pickedCard == k ? -1 : k;
    }
    int focus = hot >= 0 ? hot : pickedCard >= 0 ? pickedCard : start;
    for (int k = start; k < end; ++k) {
        auto r = menu.tileRect(k);
        bool picked = !menu.reveal && k == pickedCard;
        bool inspect = k == hot || (menu.reveal && k == focus);
        float x = r.left, y = r.top - (picked ? 8 : inspect && !reduced ? 5 : 0);
        float w = r.width, h = r.height;
        C edge = picked ? gold : inspect ? teal : theme.edge;
        box(x - 2, r.top + 6, w + 4, h + 2, C(0, 0, 8, 158));
        if (picked || inspect) {
            float pulse = reduced ? 0.f : 8.f * sin(now * 5);
            for (int pad : {9, 6, 3})
                box(x-pad, y-pad, w+2*pad, h+2*pad, opacityOf(edge, 90 - pad*8 + pulse));
        }
        pic(card(menu.tiles[k].id), x, y, w, h);
        box(x-2, y-2, w+4, h+4, C::Transparent, edge, picked || inspect ? 3 : 1);
        if (picked) choiceTick(x + w - 6, y + 6);
    }

    const auto &tile = menu.tiles[focus];
    rawText(cardInfo(hero, tile.id).name, 1109, 122, 23, ink, true, 324, true);
    rawText(cardGuide(hero, tile.id).timing, 1109, 150, 16, teal, true, 326, true);
    pic(card(tile.id), 946, 171, 326, 526);
    box(945, 170, 328, 528, C::Transparent, menu.reveal ? teal : focus == pickedCard ? gold : theme.edge, 2);

    // Status actions, passing, and ending a search must remain reachable even
    // when all the cards of a large hand are shown on a different page.
    int alternate = -1, otherCount = menu.other.size();
    if (otherPage && button("<", 178, 642, 44, 48)) --otherPage;
    if ((otherPage + 1) * 3 < otherCount && button(">", 846, 642, 44, 48)) ++otherPage;
    for (int k = otherPage * 3; k < min(otherCount, otherPage * 3 + 3); ++k) {
        auto r = menu.otherRect(k);
        int i = menu.other[k];
        if (r.contains(mouse)) alternate = i;
        if (button(choiceLabel(i), r.left, r.top, r.width, r.height, false, 18)) {
            choiceSelected(i);
            return;
        }
    }
    if (menu.reveal) {
        glyph(Lock, 1047, 752, 1.1f, soft);
        rawText("仅你可见", 1074, 752, 20, soft, true);
        rawText(alternate == menu.other[0] ? "展示这组牌，然后从牌库检索升级牌。" :
                alternate >= 0 ? "保密并自己决定这组牌的顺序。" : "展示后，对方可以在对局记录中看到这组牌。",
                182, 752, 19, ink, false, 700);
        return;
    }

    int previewMove = tile.moves.front();
    if (pickedCard >= 0) {
        auto &options = menu.tiles[pickedCard].moves;
        int n = options.size();
        for (int k = 0; k < n; ++k) {
            auto r = CardMenu::confirmRect(k, n);
            if (r.contains(mouse)) previewMove = options[k];
            if (button(verb(options[k]), r.left, r.top, r.width, r.height, n == 1 || r.contains(mouse), n == 1 ? 23 : 19)) {
                choiceSelected(options[k]);
                return;
            }
        }
    } else {
        box(946, 724, 326, 58, theme.panel, theme.edge, 1);
        glyph(Hand, 1047, 753, 1.12f, soft);
        rawText("选择一张牌", 1075, 753, 20, soft, true);
    }

    if (alternate >= 0) previewMove = alternate;
    const auto &m = moves[previewMove];
    if (m.size() > 4 && m[4].contains("forecast")) {
        impactPreview(m, 178, 720, 716);
    } else {
        string hint;
        if (alternate >= 0) {
            string label = choiceLabel(alternate);
            if (label == "允许获得") hint = "保留手牌，允许对方获得该状态。";
            else if (label == "允许结算") hint = "保留手牌，让对方的防护生效。";
            else if (label.find("承受") == 0) hint = "保留防护资源，接受当前伤害。";
            else if (label.find("结束") == 0) hint = "跳过剩余选择，继续结算。";
            else hint = label;
        } else if (pickedCard >= 0) hint = "已选   " + cardInfo(hero, menu.tiles[pickedCard].id).name;
        else if (discard) hint = "弃牌不会触发牌面效果，也不消耗 CP。";
        else if (primary == "放回牌顶") hint = "选一张放回牌顶或牌底，其余牌留在手中。";
        else hint = primary;
        if (alternate >= 0 || pickedCard < 0) text(hint, 182, 752, 19, alternate >= 0 ? ink : soft, true, 694);
        else rawText(hint, 182, 752, 20, gold, true, 694);
    }
}
