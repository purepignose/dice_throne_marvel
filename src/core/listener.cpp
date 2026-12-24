#include "listener.h"
#include "battlestate.h"
#include <memory>
#include <algorithm>
static std::vector<std::unique_ptr<Listener>> listeners;
void fireEvent(Event *e, bool takeOwnership) {
    std::unique_ptr<Event> owned(takeOwnership ? e : nullptr);
    for (auto &l : listeners) {
        if (e->cancelled)
            return;
        l->on(e);
    }
}
void registListener(Listener *l) { listeners.emplace_back(l); }
struct KineticDamageListener : Listener {
    void on(Event *e) override {
        if (e->type != "DealDamage")
            return;
        auto *d = static_cast<DealDamage *>(e);
        if (!d->preview || !d->attack || !d->source || d->amount <= 0)
            return;
        if (d->damageType == "真实" || d->damageType == "附属")
            return;
        if (d->source->limits.count("kinetic_energy"))
            d->amount += d->source->getStatus("kinetic_energy") / 2;
    }
};
struct FinalDamageListener : Listener {
    void on(Event *e) override {
        if (e->type != "DealDamage")
            return;
        auto *d = static_cast<DealDamage *>(e);
        if (!d->preview && d->amount > 0)
            d->target->loseHP(d->amount);
    }
};

// 基础收口

struct GainStatusListener : Listener {
    void on(Event *e) {
        if (e->type != "GainStatus")
            return;
        auto *d = static_cast<GainStatus *>(e);
        d->target->gotStatus(d->statusId, d->amount);
    }
};

struct LoseStatusListener : Listener {
    void on(Event *e) {
        if (e->type != "LoseStatus")
            return;
        auto *d = static_cast<LoseStatus *>(e);
        d->target->lostStatus(d->statusId, d->amount);
    }
};

struct HealHPListener : Listener {
    void on(Event *e) {
        if (e->type != "HealHP")
            return;
        auto *d = static_cast<HealHP *>(e);
        d->target->healHP(d->amount);
    }
};

struct GainCPListener : Listener {
    void on(Event *e) {
        if (e->type != "GainCP")
            return;
        auto *d = static_cast<GainCP *>(e);
        d->target->addCP(d->amount);
    }
};

struct SpendCPListener : Listener {
    void on(Event *e) {
        if (e->type != "SpendCP")
            return;
        auto *d = static_cast<SpendCP *>(e);
        d->target->spendCP(d->amount);
    }
};

// 注册所有Listener（顺序决定执行顺序）

void initListeners() {
    listeners.clear();
    registListener(new KineticDamageListener);
    registListener(new GainStatusListener);
    registListener(new LoseStatusListener);
    registListener(new HealHPListener);
    registListener(new GainCPListener);
    registListener(new SpendCPListener);
    registListener(new FinalDamageListener);
}
