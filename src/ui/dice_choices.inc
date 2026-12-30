// A die is identified by its place in the roll, including when faces repeat.
// Tapping previews a choice locally. Only the confirmation sends a move.
bool UI::choiceDie(int face, int art, float cx, float cy, int size, bool picked, bool enabled) {
    float x = cx - size / 2, top = cy - size / 2;
    bool hot = enabled && over(x - 6, top - 12, size + 12, size + 23);
    float y = top - (picked ? 10.f : hot && !reduced ? 5.f : 0.f);
    box(x - 3, top + 6, size + 6, size + 3, C(1, 5, 14, 168));
    pic(die(face, art), x, y, size, size, {}, enabled ? 255 : 82);
    if (enabled) dieGlow(x, y, size, picked, hot);
    if (picked) choiceTick(x + size - 8, y + 7);
    return hot && clicked;
}

void UI::pickEffectDice(const vector<int> &ids) {
    const auto &j = link.state;
    const auto &moves = j["moves"];
    const auto &faces = j["effectDice"];
    int first = moves[ids.front()][4]["diceMask"];
    bool hypnotize = j.value("question", "").find("催眠")==0;
    bool pair = (first & (first - 1)) != 0;
    int need = pair ? 2 : 1;
    int n = faces.size();
    bool upgraded = pair && upgradedFor(1, j["effectRoller"]);
    dialogPlate(268, 217, 904, 466);
    if (pair)
        rawText(upgraded ? "连锁闪电 II" : "连锁闪电", 317, 280, 33, theme.highlight, true, 490);
    else {
        token({{"id", hypnotize?"hypnosis":"beam"}}, 312, 257, 47);
        rawText(hypnotize?"催眠":"宇宙光束", 370, 280, 33, theme.highlight, true, 440);
    }
    rawText(pair ? "选择两颗骰子" : "选择一颗骰子", 906, 280, 20, ink, true, 156);
    box(316, 325, 808, 1, theme.edge);
    int size = n > 4 ? 124 : n > 3 ? 148 : 166;
    int step = size + (n > 4 ? 36 : 47);
    for (int k = 0; k < n; ++k) {
        float center = 720 + (k - (n - 1) * .5f) * step;
        auto old = find(pickedDice.begin(), pickedDice.end(), k);
        if (!choiceDie(faces[k], -2, center, 448, size, old != pickedDice.end(), true)) continue;
        if (old != pickedDice.end())
            pickedDice.erase(old);
        else {
            if (int(pickedDice.size()) == need) pickedDice.erase(pickedDice.begin());
            pickedDice.push_back(k);
        }
    }
    for (int k = 0; k < need; ++k) {
        float x = 1102 - (need - k - 1) * 32;
        slant(x, 267, 20, 26, 5, k < int(pickedDice.size()) ? C(255, 206, 82) : theme.edge);
    }
    // Match only offers supplied by the host, independent of list order.
    int bits = 0, move = -1;
    for (int k : pickedDice) bits |= 1 << k;
    for (int id : ids)
        if (moves[id][4]["diceMask"] == bits) move = id;
    box(316, 566, 808, 1, theme.edge);
    if (pair) {
        rawText("独立伤害", 321, 619, 20, soft, true);
        rawText(upgraded ? "3" : "2", 431, 619, 34, ink, true, 40, true);
        for (int k = 0; k < 2; ++k) {
            float x = 489 + k * 10;
            line(x, 611, x + 7, 619, 3, theme.glow);
            line(x + 7, 619, x, 627, 3, theme.glow);
        }
    }
    int x = pair ? 554 : 321;
    rawText(hypnotize?"对手重投":pair ? "攻击伤害" : "攻击加成", x, 619, 20, soft, true);
    string points = move < 0 ? "—" : hypnotize?"第 "+to_string(pickedDice.front()+1)+" 颗":(pair ? "" : "+") + num(moves[move][4]["value"]);
    rawText(points, x + 138, 619, 36, move < 0 ? soft : theme.highlight, true, 90, true);
    if (move >= 0) {
        if (button("确认选择", 862, 588, 260, 62, true, 22)) {
            action = move;
            info = page = 0;
        }
    } else {
        bevel(862, 588, 246, 62, 14, theme.edge, theme.bg);
        rawText("还需选 " + to_string(need - int(pickedDice.size())) + " 颗", 992, 619, 20, soft, true, 228, true);
    }
}

void UI::pickStatusDice(const map<string, Cards> &groups) {
    auto &j = link.state;
    auto &moves = j["moves"];
    auto &dice = j["dice"];
    int n = dice.size();
    dialogPlate(268, 149, 904, 602);
    bool defense = diceSource == "slot7", tax = diceSource=="slot0";
    bool bell=diceSource=="bell";
    bool reroll = tax || diceSource=="seed" || diceSource=="advantage";
    bool inspectSkill = false;
    if ((defense || diceSource == "prob") && groups.count("slot7") && groups.count("prob")) {
        // Two different ways to spend the same token. A change of source
        // must discard the old die and pending face, including single-face picks.
        bool normalTab = button("操控概率", 312, 181, 226, 62, !defense, 23);
        bool defenseTab = button("双重麻烦 II", 550, 181, 240, 62, defense, 23);
        inspectSkill = over(550, 181, 240, 62);
        if ((normalTab && defense) || (defenseTab && !defense)) {
            defense = defenseTab;
            diceSource = defense ? "slot7" : "prob";
            chosenDie = preview = -1;
        }
    } else if (defense || tax) {
        glyph(Upgrade, 337, 213, 1.8f, theme.highlight);
        rawText(tax ? "教会税" : "双重麻烦 II", 379, 213, 30, theme.highlight, true);
        inspectSkill = over(313, 182, 282, 60);
    } else {
        token({{"id", diceSource}}, 313, 189, 50);
        rawText(str(catalog[diceSource]["name"]), 379, 213, 30, theme.highlight, true, 420);
    }
    const auto &ids = groups.at(diceSource);
    string hint = reroll ? "选择一颗自己的骰子" : defense ? "防御骰任意改点 · 仅限一次" :
                  diceSource == "prob" ? "偶数 ±1 · 6 只能改为 5" : "选择要改的骰子";
    rawText(hint, 971, 213, 19, ink, true, 304, true);
    box(316, 258, 808, 1, theme.edge);
    for (int k = 0; k < n; ++k) {
        bool valid = any_of(ids.begin(), ids.end(), [&](int i) { return moves[i][4]["diceMask"] == (1 << k); });
        float x = 720 + (k - (n - 1) * .5f) * 153;
        if (choiceDie(dice[k], k, x, 358, 110, chosenDie == k, valid)) {
            chosenDie = chosenDie == k ? -1 : k;
            preview = -1;
        }
    }
    vector<int> targets;
    if (chosenDie >= 0)
        for (int i : ids)
            if (moves[i][4]["diceMask"] == (1 << chosenDie)) targets.push_back(i);
    if (bell && !targets.empty()) {
        if(targets.size()==1)preview=targets.front();
        for(int k=0;k<int(targets.size());++k){
            int id=targets[k], x=720+(2*k+1-int(targets.size()))*161;
            bool six=moves[id][4]["targetFace"]==6;
            if(button("",x-144,476,288,111,preview==id,21))preview=id;
            if(six)pic(die(6,chosenDie),x-119,495,72,72);
            else token({{"id","bell"}},x-119,495,72);
            rawText(six?"3 枚 · 改为 6":"1 枚 · 重投",x+38,532,23,ink,true,164,true);
        }
        reroll=preview>=0 && moves[preview][4]["targetFace"]==0;
    } else if (reroll) {
        if (!targets.empty()) preview=targets.front();
        string cost=tax?"1 CP":diceSource=="advantage"?"1 战术优势":"幼种树灵";
        rawText(preview>=0?"花费 "+cost+" 重投选中的骰子":"点选亮边骰子",720,535,22,ink,true,646,true);
    } else if (targets.empty()) {
        rawText("点选亮边骰子查看可改的骰面", 720, 535, 21, soft, false, 646, true);
    } else {
        if (targets.size() == 1) preview = targets.front();
        line(710, 440, 720, 449, 3, theme.highlight);
        line(720, 449, 730, 440, 3, theme.highlight);
        for (int k = 0; k < int(targets.size()); ++k) {
            int id = targets[k];
            float x = 720 + (k - (int(targets.size()) - 1) * .5f) * 136;
            if (choiceDie(moves[id][4]["targetFace"], chosenDie, x, 543, 98, preview == id, true))
                preview = id;
        }
    }
    box(316, 630, 808, 1, theme.edge);
    if(!bell || preview>=0)impactPreview(moves[preview>=0?preview:ids.front()], 317, 657, 470);
    if (preview >= 0) {
        if (button(reroll ? "确认重投" : "确认修改", 862, 657, 260, 62, true, 22)) {
            action = preview;
            info = page = 0;
            diceSource.clear();
            chosenDie = preview = -1;
        }
    } else {
        bevel(862, 657, 246, 62, 14, theme.edge, theme.bg);
        rawText(reroll ? "确认重投" : "确认修改", 992, 688, 20, soft, true, 228, true);
    }
    if (inspectSkill && !clicked) choicePreview(moves[groups.at(tax ? "slot0" : "slot7").front()]);
}
