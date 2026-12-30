// Only explain cards without a legal play. Never use a hint to authorize a move.
// The owner receives the message, not the flags or another player's hand.
string Game::cardBlock(int id) {
    int a = actor, h = heroes[a];
    auto def = cardInfo(h, id);
    bool mine = active == a, main = mine && (phase == Main || phase == After);
    auto flag = [&](const string &key) {
        auto it = flags[a].find(key);
        return it == flags[a].end() ? 0 : it->second;
    };
    auto status = [&](const string &key) { return countStatus(a, key); };
    if (spinning) return "请先停骰，再查看可用的牌。";
    if (!rollDone && !pending.empty()) return "请点「继续选择」，先处理当前效果。";
    if (extraCard) return "请先完成上一张牌的骰子操作。";
    if (stunned(a)) return "眩晕中，攻击结束前不能行动。";
    if (!canPlay(a)) return "深红系带生效，当前不能出牌。";
    if (h==Gunslinger && id==29 && (!rollDone || effectName!="重新装弹" || roller!=a))
        return "先花费重新装弹，等判定骰停下后使用。";
    if (rollDone && !editsDie(h, id) && !isInstant(h,id) && !(h==Gunslinger && id==29))
        return "请先确认当前效果骰，再继续原来的操作。";
    if (rollDone && editsDie(h, id) && !rollPhase() && !isInstant(h, id))
        return "当前不在投掷阶段，只能用瞬时牌或可用的状态改骰。";
    if (inReply() && !isInstant(h, id)) return "当前是瞬时响应，暂时不能出这张牌。";
    if (phase == Discard && !isInstant(h, id))
        return canSell() ? "弃牌阶段只能出售这张牌。" : "手牌已符合上限，可以结束回合。";
    int cost = h == Captain && id == 27 ? 1 : fee(a, id);
    if (p[a].cp < cost) return "费用不足，还差 " + to_string(cost - p[a].cp) + " CP。";
    if (def.slot >= 0) {
        if (!canUpgrade(a, id))
            return "该技能已安装同级或更高等级的升级。";
        if (h == Widow) return "请等到自己的主要阶段或可出牌的投掷阶段。";
        return "升级要等到自己的主要阶段。";
    }
    if (h >= Barbarian && id >= 19 && !editsDie(h,id)) {
        if (h==Krampus && id==31) return "需要一个此刻可激活的废弃娃娃，已激活过的本回合不能再用。";
        if (h==Krampus && id==27 && main && !status("gift"))return "需要 1 枚礼物。";
        if (h==Krampus && id>=28 && id<=30){
            int doll=id==28?1:id==29?2:0;
            if(id==30 && countStatus(1-a,"coal")<2)return "对手需要至少 2 枚煤块。";
            return "须在自己的攻击修正或伤害结算时，配合尚未激活的"+dollNames[doll]+"使用。";
        }
        if (def.timing==RollAction && !rollPhase()) return "请等到投掷阶段再使用。";
        if (h==Santa && id==26 && main && status("nog")<5) return "需要 5 蛋酒，当前有 "+to_string(status("nog"))+" 枚。";
        if (h==Santa && id==28) return "在乖不乖啊判定对手不乖后，防御开始前使用。";
        if (h==Santa && id==30 && !status("bell")) return "需要自己的圣诞铃铛来增加伤害。";
        if (h==VampireLord && id==33 && main && !status("blood")) return "需要至少 1 枚鲜血之力换取 CP。";
        if (h==Treant && id==28) return "双方都已拥有生命源泉。";
        if (h==Treant && id==29 && !spirits(a)) return "需要先养成一个树灵。";
        if (h==Treant && id==31 && main) return "现在没有可升级的树灵。";
        if (h==Ninja && id==32 && pile[a].hand.size()<2) return "雾隐还需要弃掉另一张手牌。";
        if (h==ShadowThief && id==29 && status("shadow")) return "暗影无法叠加，也不能延长已有暗影。";
        if (def.timing == MainAction && (!main || maintaining || !bursts.empty()))
            return "请等到自己的主要阶段 I 或 II。";
        if (def.timing == AttackBoost && (!mine || (phase != Attack && phase != Final) || !bursts.empty()))
            return "在自己的攻击修正或伤害结算阶段使用。";
        if (def.timing == AttackBoost && exchange.incoming[1 - a].kind == Kind::Pure)
            return "真实伤害不能进行攻击修正。";
        if (def.timing==ReceiveHit) return "对手攻击你时，等到伤害结算、确认扣血前使用。";
        if (def.timing==PostHit) return "造成攻击伤害后自动询问，无须手动打出。";
        if (h==MoonElf && id==32) return "双方的闪避已达到上限。";
        return def.detail;
    }
    if (h == Doctor && id >= 19 && id <= 27 && flag("prepared"))
        return "本回合已准备过法术，请等到下个自己的回合。";
    bool mainCard = id <= 4 || (id >= 19 && !isInstant(h, id) &&
        ((h == Panther && (id <= 28 || id == 33)) || (h == Thor && id == 34) ||
         (h == Miles && (id <= 26 || id == 33)) || (h == Loki && (id <= 28 || id >= 32)) ||
         ((h == Widow || h == Doctor || h == Witch || h == Captain) && (id <= 28 || id == 33))));
    if (mainCard && (!main || maintaining || !bursts.empty() || rollDone))
        return "这张牌要在自己的主要阶段 I 或 II 打出。";
    if (id == 1) return "没有可转移到另一名玩家身上的状态。";
    if (id == 2 || id == 4 || id == 7) return "场上没有可移除的状态。";
    if (h == Panther && (id == 27 || id == 32)) {
        if (id == 32 && status(suit)) return "你已拥有振金战甲，不能重复获得。";
        return "需要 2 枚动能，当前有 " + to_string(status(energy)) + " 枚。";
    }
    if (h == Thor && id == 31) return "妙尔尼尔已在手中，无需召回。";
    if (h == Thor && id == 33) return "本回合已飞掷 " + to_string(flag("throws")) + " 次，需要 2 次。";
    if (h == Loki && id == 31) return "双方都没有诡计多端标记。";
    if (editsDie(h, id)) {
        if (!rollDone && !bursts.empty()) return "正在处理动能爆发，此时不能改骰。";
        if (!diceOpen())
            return phase == Final || phase == Attack ? "改骰时机已过，请等下一次可修改的投掷。"
                                                     : "请等可修改的骰子停下后再用。";
        if (faces.empty()) return "还没有骰面，请先投骰并停骰。";
        if ((id == 12 || id == 14 || id == 18 || (h == Witch && id == 30) ||
             (h == Thor && id == 28)) && roller != a) return "现在是对方的骰子，这张牌只能用于己方。";
        if ((id == 16 || (h==CursedPirate && id==24) || (h == Witch && id == 31)) && roller == a)
            return "现在是己方骰子，这张牌只能用于对方。";
        if (h == Witch && id >= 31 && status("prob") < id - 30)
            return "还差 " + to_string(id - 30 - status("prob")) + " 枚操控概率。";
        if (id == 11 || (h==ShadowThief && id==31 && status("shadow"))) return "需要至少两颗可以修改的骰子。";
        if (id == 14) return "需要两颗点数不同的己方骰子。";
        if (id == 18) return "己方骰子已经全部是 6。";
        if (h == Witch && id == 31) return "对方骰子已经全部是 1。";
        return "当前这组骰子不允许使用此牌。";
    }
    if (id == 15) return "请等到进攻投掷或技能响应时增加投掷次数。";
    if (id == 17) return "只有进入防御投掷后才能增加防御次数。";
    if (h == Miles && id == 27) {
        if (phase != Defense || roller != a) return "请等到自己投防御骰。";
        return defenseMode ? "本次蜘蛛感应已被修改。" : "本次选择了反击，需要选择蜘蛛感应。";
    }
    if (h == Panther && id == 29) {
        if (!mine || phase != Attack) return "只可在我方攻击修正时打出，须早于防御。";
        return "本次攻击不是可防御的普通攻击。";
    }
    if ((h == Panther && id == 30) || (h == Doctor && (id == 29 || id == 31)) ||
        (h == Miles && id == 28) || (h == Widow && id == 30) ||
        (h == Loki && (id == 29 || id == 30)) || (h == Captain && id == 29)) {
        if (!mine) return "现在是对方回合，这张牌只能强化自己的进攻。";
        if (!bursts.empty()) return "请先处理动能爆发。";
        if (phase != Attack && phase != Final && !(h == Captain && phase == Defense))
            return "当前不在可强化攻击的时机，请等到攻击修正。";
        if (h == Doctor && id == 31 && book[a].empty()) return "维山帝之书中没有已准备的法术。";
        if (h == Miles && !status("stealth")) return "缺少隐形，无法强化攻击。";
        if (h == Captain) {
            if (flag("beam")) return "本回合已经使用过宇宙光束。";
            if (beamTurns[a].empty() || beamTurns[a].back() != turn)
                return "需要一枚本回合新获得的宇宙光束。";
        }
        return "当前伤害不能用这张牌强化。";
    }
    if (!bursts.empty() && !isInstant(h, id) && (maintaining || phase < Roll || phase > Final))
        return "当前爆发发生在投掷阶段外，不能用投掷阶段牌。";
    if (bursts.empty() && phase != Final)
        return "请等到伤害结算，再在确认扣血前使用。";
    auto &hit = exchange.incoming[a];
    if (ultimate || (bursts.empty() && hit.kind == Kind::Ultimate)) return "终极伤害不能防止。";
    if (id == 10) return "当前没有可防止的待结算伤害。";
    if (bursts.empty() ? !hit.preventable() : (bursts.front() == a || !burstTotal()))
        return "我方没有可防止的待结算伤害。";
    if (h == Panther && id == 31) return "需要振金战甲才能保护自己。";
    if (h == Captain && id == 31) return "需要至少一枚光辉。";
    if (h == Widow && id == 29) return "本次敏捷尚未投出 5 或 6。";
    if (h == Thor && id == 29) return "需要 2 枚驭电，当前有 " + to_string(status("bolt")) + " 枚。";
    if (!bursts.empty() || !hit.attack) return "需要受到攻击，反击或独立伤害不满足条件。";
    if (h == Thor && id == 30) return "当前伤害不足以击倒你。";
    if (h == Miles && id == 29) return "本次蜘蛛感应没有成功减伤。";
    if (h == Miles && id == 30) return "缺少隐形，无法抵挡攻击。";
    return "需要在对方进攻造成伤害时使用。";
}
