//监听器

#include "listener.h"
#include "battlestate.h"
#include <iostream>

static std::vector<Listener*> listeners;

void fireEvent(Event* e,bool takeOwnership = true){
    if(e->cancelled){
        if(takeOwnership) delete e;
        return;
    };
    for(auto* l : listeners){
        l->on(e);
    };
    if(takeOwnership) delete e;
}

void registListener(Listener* l){
    listeners.push_back(l);
}


//黑豹

struct VibraniumSuitListener : Listener{   //被动：龟壳
    void on(Event* e){
        if(e->type != "DealDamage") return;
        auto* d = static_cast<DealDamage*>(e);
        if(d->damageType == "不可防御" or d->damageType == "终极" or d->damageType == "附属" or d->damageType == "真实") return;
        if(!d->target->hasStatus("vibranium_suit")) return;
        
        int shjm = std::min(d->amount,3);
        d->amount -= shjm;


        fireEvent(new LoseStatus{d->target, "vibranium_suit",1});
    }
};

struct KineticDamageListener : Listener{    //被动，动能加伤
    void on(Event* e){
        if(e->type != "DealDamage") return;
        auto* d = static_cast<DealDamage*>(e);
        if(d->damageType == "真实" or d->damageType == "附属") return;
        if(d->amount <= 0) return;
        if(!d->source) return;    //source 为空（如动能爆发）时跳过动能加伤

        int dnsl = d->source->getStatus("kinetic_energy");
        d->amount += dnsl/2;
    }
};

struct KineticGetListener : Listener{    //被动，受伤+动能
    void on(Event* e){
        if(e->type != "DealDamage") return;
        auto* d = static_cast<DealDamage*>(e);

        if(d->amount >= 1){
            fireEvent(new GainStatus{d->target, "kinetic_energy", 1});
        }
    }
};


struct KinecBlurListener :Listener{    //动能满8个爆发
    void on(Event* e){
        if (e->type != "GainStatus") return;
        auto* d = static_cast<GainStatus*>(e);
        if(d->statusId != "kinetic_energy") return;
        int current = d->target->getStatus("kinetic_energy");
        if (current + d->amount < 8) return;
        //抽两张牌等手牌系统的时候再添加

        fireEvent(new LoseStatus{d->target, "kinetic_energy", current + d->amount});
        fireEvent(new GainCP{d->target, 2});
        fireEvent(new DealDamage{nullptr, d->target, 5, "不可防御"});

        d->cancelled = true;
    }
};


struct FinalDamageListener : Listener{    //最终伤害结算
    void on(Event* e){
        if(e->type != "DealDamage") return;
        auto* d = static_cast<DealDamage*>(e);
        
        d->target->loseHP(d->amount);
    }
};


//基础收口

struct GainStatusListener : Listener{
    void on(Event* e){
        if(e->type != "GainStatus") return;
        auto* d = static_cast<GainStatus*>(e);
        d->target->gotStatus(d->statusId, d->amount);
    }
};

struct LoseStatusListener : Listener{
    void on(Event* e){
        if(e->type != "LoseStatus") return;
        auto* d = static_cast<LoseStatus*>(e);
        d->target->lostStatus(d->statusId, d->amount);
    }
};

struct HealHPListener : Listener{
    void on(Event* e){
        if(e->type != "HealHP") return;
        auto* d = static_cast<HealHP*>(e);
        d->target->healHP(d->amount);
    }
};

struct GainCPListener : Listener{
    void on(Event* e){
        if(e->type != "GainCP") return;
        auto* d = static_cast<GainCP*>(e);
        d->target->addCP(d->amount);
    }
};

struct SpendCPListener : Listener{
    void on(Event* e){
        if(e->type != "SpendCP") return;
        auto* d = static_cast<SpendCP*>(e);
        d->target->spendCP(d->amount);
    }
};


//注册所有Listener（顺序决定执行顺序）

void initListeners() {
    //被动技能（先执行，可以修改事件）
    registListener(new VibraniumSuitListener);
    registListener(new KineticDamageListener);
    registListener(new KineticGetListener);
    registListener(new KinecBlurListener);

    // 基础收口（后执行，把事件落盘到 BattleState）
    registListener(new GainStatusListener);
    registListener(new LoseStatusListener);
    registListener(new HealHPListener);
    registListener(new GainCPListener);
    registListener(new SpendCPListener);

    // 最终伤害结算（放在最后）
    registListener(new FinalDamageListener);
}

