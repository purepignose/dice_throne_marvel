// The host decides legality through moves(). This table explains the usual window
// even when inspecting a discarded card or an opponent's installed upgrade.
struct CardGuide {
    string timing, detail;
};

static CardGuide cardGuide(int h, int id) {
    const string main = "我方主要阶段 I 或 II";
    const string quick = "瞬时行动 · 双方回合均可，轮到你响应时也可用";
    const string dice = "投掷阶段 · 进攻、防御或效果骰停下后，确认前";
    const string attack = "我方进攻 · 攻击修正或伤害结算";
    const string protect = "投掷阶段 · 伤害结算，确认扣血前";
    const string incoming = "受到攻击 · 伤害结算，确认扣血前";
    const string rollOne = "打出后投一颗骰子，按牌面结算。";
    switch (id) {
    case 1: return {main, "选一个可转移的状态，移给另一名玩家。"};
    case 2: return {main, "选一名持有可移除状态的玩家，移除其全部可移除状态。"};
    case 3: return {main, "投一颗骰子，获得点数一半的 CP，向上取整。"};
    case 4: return {main, "从任意玩家身上移除一个可移除的状态。"};
    case 5: return {quick, "直接抽三张牌，无需选择目标。"};
    case 6: return {quick, "直接抽两张牌，无需选择目标。"};
    case 7: return {quick, "移除一个可移除的状态，可在对方花费前响应。"};
    case 8: return {quick, "任意投骰停下后，让一颗骰子加或减 1，不可越过 1 或 6。"};
    case 9: return {quick, "立即获得 2 CP。"};
    case 10: return {"投掷阶段 · 减伤，含可防止的独立伤害", "等到「伤害结算」，在确认扣血前选择要保护的玩家。"};
    case 11: return {dice, "需要至少两颗骰子，依次修改两颗不同的骰子。"};
    case 12: return {dice, "重投自己的骰子，第一次后可再重投一次，也可提前结束。"};
    case 13: return {"投掷阶段 · 停骰后修改任一方的一颗骰子", "可在「技能响应」改进攻骰，也可在效果判定时修改效果骰。"};
    case 14: return {dice, "把自己的一颗骰子改成另一颗己方骰子的点数。"};
    case 15: return {"投掷阶段 · 进攻投掷或技能响应", "给当前进攻方增加一次投掷机会，宣告技能后也可使用。"};
    case 16: return {dice, "选择对方的一颗骰子，要求对方重投。"};
    case 17: return {"投掷阶段 · 防御投掷", "给当前防御方增加一次投掷机会，须在确认防御前使用。"};
    case 18: return {dice, "选择自己一颗点数不是 6 的骰子，将它改成 6。"};
    }
    int slot = cardInfo(h, id).slot;
    if (slot >= 0)
        return {h == Widow ? "我方主要阶段或双方的投掷阶段" : main,
                upgradeTier(h, id) == 3 ? "可直接升至 III。已有 II 时只需补足差价，旧牌保留在下方。" :
                "升级对应技能，不能重复安装或降低等级。"};
    if (h >= Barbarian) {
        const auto def = cardInfo(h, id);
        if(h==Krampus && id==31)return {"瞬时行动 · 激活一个废弃娃娃时",def.detail};
        if(h==Krampus && id>=28 && id<=30)return {"投掷阶段 · 激活"+dollNames[id==28?1:id==29?2:0]+"时",def.detail};
        if(h==Santa && id==28)return {"攻击修正 · 乖不乖啊判定为不乖后",def.detail};
        switch (def.timing) {
        case MainAction: return {main, def.detail};
        case InstantAction: return {quick, def.detail};
        case AttackBoost: return {attack, def.detail};
        case ReceiveHit: return {protect, def.detail};
        case PostHit: return {"攻击伤害生效后 · 符合条件时自动询问", def.detail};
        default: return {"投掷阶段", def.detail};
        }
    }
    if (h == Doctor && id <= 27)
        return {main + " · 每回合限一次常规准备", "先准备到维山帝之书，之后由允许施法的技能或卡牌施放。"};
    switch (h) {
    case Panther:
        switch (id) {
        case 27: return {main, "花费 2 枚动能，获得 3 CP。"};
        case 28: return {main, "投一颗骰子，获得点数一半的动能，向上取整。"};
        case 29: return {"我方进攻 · 攻击修正，防御前", "仅限可防御的普通攻击，使其变为不可防御。"};
        case 30: return {attack, "投五颗骰子，每颗 1–3 为本次攻击增加 1 点伤害。"};
        case 31: return {"瞬时减伤 · 我方即将受伤时", "消耗振金战甲，防止最多 6 点可防止的伤害。"};
        case 32: return {quick, "没有振金战甲时，花费 2 枚动能获得战甲。"};
        case 33: return {main, rollOne};
        }
        break;
    case Thor:
        switch (id) {
        case 28: return {dice, "把己方一颗骰子改为 4 或 5，包括破防等效果骰。"};
        case 29: return {protect, "花费 2 枚驭电防止我方伤害，投掷阶段的独立伤害也可防止。"};
        case 30: return {incoming, "限本次攻击足以击倒你时使用，投出 4 或 5 保留 1 HP。"};
        case 31: return {quick, "召回在外的妙尔尼尔，共获得 2 枚驭电和 1 CP。"};
        case 32: return {quick, "抽一张牌并获得 2 枚驭电。"};
        case 33: return {quick, "本回合至少飞掷过两次妙尔尼尔，召回不计入次数。"};
        case 34: return {main, rollOne};
        }
        break;
    case Doctor:
        switch (id) {
        case 28: return {main, "获得 2 枚预感。"};
        case 29: return {attack, "投两颗骰子强化攻击，按结果处理施法与深红系带。"};
        case 30: return {incoming, "对方进攻且伤害可防止时，投两颗骰子防护。"};
        case 31: return {attack, "需要维山帝之书中至少有一张已准备的法术。"};
        case 32: return {quick, "选择一名英雄，使其获得即视感。"};
        case 33: return {main, rollOne};
        }
        break;
    case Miles:
        switch (id) {
        case 23: return {main, "为自己治疗 3 点。"};
        case 24: return {main, "获得 2 CP。"};
        case 25: return {main, "对对方施加落网。"};
        case 26: case 33: return {main, rollOne};
        case 27: return {"我方防御 · 选择蜘蛛感应后", "须选择投两颗的蜘蛛感应，在确认防御前使用。"};
        case 28: return {attack, "消耗隐形使攻击增加 3 点伤害，不能强化真实伤害。"};
        case 29: return {incoming, "本次蜘蛛感应已成功减伤时才能反击。"};
        case 30: return {incoming, "消耗隐形，防止最多 3 点攻击伤害。"};
        case 31: return {quick, "获得隐形。"};
        case 32: return {quick, "获得连击，发动连击每回合限一次。"};
        }
        break;
    case Widow:
        switch (id) {
        case 27: return {main, "查看牌顶 5 张，展示其中所有升级牌。对手确认后拿取升级牌，重排其余牌。"};
        case 28: return {main, "放置炸弹，已升级至少四项技能时还有额外效果。"};
        case 29: return {protect, "本次敏捷投出 5 或 6 后，防止我方剩余伤害。"};
        case 30: return {attack, "按本回合升级次数强化攻击。"};
        case 31: return {incoming, "受到可防止的攻击伤害时，投两颗骰子结算。"};
        case 32: return {quick, "获得 2 枚敏捷。"};
        case 33: return {main, rollOne};
        }
        break;
    case Witch:
        switch (id) {
        case 27: case 33: return {main, rollOne};
        case 28: return {main, "获得终极魔法。"};
        case 29: return {incoming, "对方进攻且伤害可防止时，投五颗骰子防护。"};
        case 30: return {dice, "把自己的一颗骰子改成 1、2 或 3。"};
        case 31: return {dice, "消耗 1 枚操控概率，把对方的一颗骰子改为 1。"};
        case 32: return {dice, "消耗 2 枚操控概率，修改任一方的一颗骰子。"};
        }
        break;
    case Captain:
        switch (id) {
        case 26: case 33: return {main, rollOne};
        case 27: return {main, "必须选择花费 1 至 3 CP，获得等量宇宙光耀。"};
        case 28: return {main, "获得一枚宇宙光束。"};
        case 29: return {"我方进攻 · 攻击修正、防御或伤害结算", "花费本回合获得的宇宙光束，每回合限一次，不能强化真实伤害。"};
        case 30: return {incoming, "对方进攻且伤害可防止时，投一颗骰子防护。"};
        case 31: return {"瞬时减伤 · 我方即将受伤时", "每花费 1 枚光辉，防止最多 3 点伤害。"};
        case 32: return {quick, "获得一枚光辉。"};
        }
        break;
    case Loki:
        switch (id) {
        case 27: return {main, "选择要封印的进攻技能。"};
        case 28: return {main, "花 1 CP 获得一枚幻象，或总共花 3 CP 获得两枚。"};
        case 29: return {attack, "投四颗骰子，按结果强化攻击并分配诡计多端。"};
        case 30: return {attack, "本回合先使用「欺天诳地」可获得更高的伤害加成。"};
        case 31: return {quick, "选择一名持有诡计多端的玩家，移除一枚并投骰。"};
        case 32: return {main, "检索并展示 1 张费用不超过 2 CP 的牌，对手确认后加入手牌并洗牌。"};
        case 33: return {main, rollOne};
        }
        break;
    }
    return {};
}
