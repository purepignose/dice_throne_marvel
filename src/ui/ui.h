#pragma once
#include "../net.h"
#include "audio.h"
#include <SFML/Graphics.hpp>
#include <map>

struct UI {
    sf::RenderTarget &screen;
    Link &link;
    sf::Font regular, bold;
    std::map<std::string, sf::Texture> textures;
    sf::Vector2f mouse{-1, -1};
    bool clicked = false, focus = false, leaving = false;
    int chosenDie = -1, preview = -1;
    void dieGlow(float x, float y, int size, bool chosen, bool hover);
    int mask = 0, selected = 0, page = 0, scroll = 0, info = 0, action = -1, handPage = 0;
    unsigned last = 0;
    sf::Clock timeline;
    float now = 0, dt = 0, spinStart = -10, stopAt = -10, phaseAt = -10, burstAt = -10, skillAt = -10,
          playedAt = -10, turnAt = -10;
    float hover[34]{}, dealt[34]{};
    struct Feedback {
        float hpAt = -10, cpAt = -10, statusAt = -10;
        int hp = 0, cp = 0;
    } feedback[2];
    json prior, catalog;
    bool reduced = false, space = false;
    int running = 0;
    float reelOffset[5]{}, rollAt = 0;
    int inspect = -1, hovered = -1, variant = 0, hoverCard = 0, originInfo = 0;
    float inspectAt = -10, peekAt = -10, upgradeAt = -10, lockAt[5]{-10, -10, -10, -10, -10};
    int previousPeek = 0, upgradeSlot = -1;
    void tiles(float x, float y, float w, float h, bool interactive);
    void skillDetail(int slot, int which, bool full);
    void previews();
    void stopControls();
    void shock(float x, float y, float age, float radius, sf::Color tint);
    int slotFor(const std::string &id);
    bool upgraded(int slot, bool ownOnly = false);
    GameAudio audio;
    bool opponent = false;
    float switchedAt = -10;
    int viewing() const;
    void switchPanel(bool other);
    void phaseHeader();
    void phaseTip();
    std::string prompt();
    void soundControl(float x, float y);
    void skillImage(int slot, float x, float y, float w, float h, bool advanced);
    int spinBits = 0, featured = 0, zoom = 0, cardScroll = 0;
    std::string announced;
    void observe();
    void gradient(float x, float y, float w, float h, sf::Color top, sf::Color bottom);
    void sparks(float x, float y, float t, sf::Color tint, float power = 1);
    void atmosphere();
    void feedbackLayer();
    void reel(int index, int face, float x);
    void tray(int i, float x);
    void trayFull(int i);
    void guide();
    void token(const json &s, float x, float y, float size);
    void tick(float time);
    std::string addr = "127.0.0.1";
    UI(sf::RenderTarget &target, Link &l);
    void box(float x, float y, float w, float h, sf::Color fill, sf::Color border = sf::Color::Transparent,
             float line = 1);
    void text(std::string s, float x, float y, int size, sf::Color color, bool strong = false,
              float width = 0, bool centered = false);
    void pic(std::string path, float x, float y, float w, float h, sf::IntRect crop = {}, int opacity = 255);
    bool over(float x, float y, float w, float h);
    bool button(std::string label, float x, float y, float w, float h, bool bright = false, int size = 18);
    void lobby();
    void player(int i, float x);
    void table();
    void modal();
    void modalContent();
    void dismiss();
    bool checkingOutside = false, inside = false;
    void dicePicker(const std::vector<int> &opts);
    void frame();
    void key(sf::Event e);
};
