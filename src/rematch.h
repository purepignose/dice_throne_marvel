#pragma once
#include "core/game.h"
#include <memory>

// Host-owned postgame state, independent of turn priority. Keep the transport,
// request counters and roster cursors alive when the old Game is discarded.
struct Rematch {
    enum Command { Invite = -20, Accept = -21, Decline = -22, Cancel = -23 };
    int from = -1, declined = -1;

    json view(Game &game, int seat, bool solo = false) const {
        auto j = game.view(seat);
        if (game.phase == Over)
            j["rematch"] = {{"from", from}, {"declined", declined}, {"solo", solo}};
        return j;
    }
    void respond(int seat, int command, std::unique_ptr<Game> &game, std::array<bool, 2> &locked,
                 bool solo = false) {
        if (!game || game->phase != Over) return;
        if (command == Invite && from == -1) {
            from = seat;
            declined = -1;
            if (!solo) return;
        } else if (command == Cancel && from == seat) {
            from = -1;
            return;
        } else if (command == Decline && from == 1 - seat) {
            declined = seat;
            from = -1;
            return;
        } else if (command != Accept || from != 1 - seat) {
            return;
        }
        game.reset();
        locked = {false, solo};
        *this = {};
    }
};
