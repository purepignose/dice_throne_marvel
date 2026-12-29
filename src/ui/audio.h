#pragma once
#include <SFML/Audio.hpp>
#include <algorithm>
#include <array>
#include <fstream>
#include <string>
#include "../../json.hpp"

// 单个客户端混音。音量、播放位置不进入对局快照。
class GameAudio {
  public:
    enum Cue { Rolling, Stop, Card, Skill, Hit, Pulse, Count };
    std::array<sf::SoundBuffer, Count> buffers;
    std::array<sf::Sound, Count> sounds;
    std::array<bool, Count> loaded{};
    int level = 70;
    bool muted = false;
    GameAudio() {
#ifndef PANTHER_TEST
        int n = 70;
        bool off = false;
        if (std::ifstream("panther-volume.txt") >> n >> off) {
            level = std::clamp(n, 10, 100);
            muted = off;
        }
#endif
        const char *files[] = {"roll", "stop", "card", "skill", "hit", "pulse"};
        for (int i = 0; i < Count; i++) {
            loaded[i] = buffers[i].loadFromFile(std::string("assets/audio/") + files[i] + ".wav");
            if (loaded[i])
                sounds[i].setBuffer(buffers[i]);
        }
        sounds[Rolling].setLoop(true);
        applyLevel();
    }
    void applyLevel() {
        constexpr float gain[] = {.48f, .82f, .76f, .51f, .58f, .47f};
        for (int i = 0; i < Count; i++)
            sounds[i].setVolume(muted ? 0.f : gain[i] * level);
    }
    void change(int delta) {
        if (!delta)
            muted = !muted;
        else {
            level = std::clamp(level + delta, 10, 100);
            muted = false;
        }
        applyLevel();
#ifndef PANTHER_TEST
        std::ofstream("panther-volume.txt") << level << ' ' << muted;
#endif
    }
    void play(Cue cue) {
        if (loaded[cue] && (!muted || cue == Rolling))
            sounds[cue].play();
    }
    void sync(const nlohmann::json &old, const nlohmann::json &state) {
        if (state.is_null()) {
            for (auto &sound : sounds)
                sound.stop();
            return;
        }
        if (state["spin"] != 0) {
            if (sounds[Rolling].getStatus() != sf::Sound::Playing)
                play(Rolling);
        } else
            sounds[Rolling].stop();
        if (old.is_null())
            return;
        if (state["stopped"] != 0 && old["spin"] != 0)
            play(Stop);
        if (state["played"] != 0)
            play(Card);
        if (state["activated"] || (state["burst"] && !old["burst"].get<bool>()))
            play(Skill);
        for (int i = 0; i < 2; i++)
            if (state["players"][i]["hp"] < old["players"][i]["hp"]) {
                play(Hit);
                break;
            }
    }
};
