#pragma once
#include "../net.h"
#include "audio.h"
#include <SFML/Graphics.hpp>
#include <map>

struct BattleTheme {
    sf::Color bg, panel, edge, glow, highlight;
};

struct UI {
    BattleTheme theme;
    sf::RenderTarget &screen;
    Link &link;
    sf::Font regular, bold;
    std::map<std::string, sf::Texture> textures;
    sf::Texture &texture(const std::string &path);
    sf::Vector2f mouse{-1, -1};
    bool clicked = false, focus = false, leaving = false;
    bool released = false;
    sf::Vector2f drop, grab;
    int drag = -1, swapFrom = -1, suggestion = -1, previewSeat = -1;
    int illusionOrder[3] = {0, 1, 2};
    void arrangeIllusions(bool recommend);
    Cards pickedDice;
    std::string diceSource;
    bool choiceDie(int face, int art, float cx, float cy, int size, bool picked, bool enabled);
    void pickEffectDice(const std::vector<int> &ids);
    static std::string dieEditSource(const json &move);
    void pickStatusDice(const std::map<std::string, Cards> &groups);
    void choiceSelected(int id);
    std::string choiceLabel(int id) const;
    int chosenDie = -1, preview = -1;
    void dieGlow(float x, float y, int size, bool chosen, bool hover);
    int mask = 0, selected = 0, page = 0, scroll = 0, info = 0, action = -1, handPage = 0;
    unsigned last = 0;
    sf::Clock timeline;
    float now = 0, dt = 0, spinStart = -10, stopAt = -10, phaseAt = -10, burstAt = -10, skillAt = -10,
          playedAt = -10, turnAt = -10;
    float hover[64]{}, dealt[64]{};
    struct Feedback {
        float hpAt = -10, cpAt = -10, statusAt = -10;
        int hp = 0, cp = 0, absorbed = 0;
        float guardAt = -10;
        int kind = -1, damage = 0;
        std::string source;
    } feedback[2];
    json prior, catalog;
    bool reduced = false, space = false;
    int running = 0;
    float reelOffset[5]{}, rollAt = 0;
    int inspect = -1, hovered = -1, variant = 0, hoverCard = 0, originInfo = 0;
    float inspectAt = -10, peekAt = -10, lockAt[5]{-10, -10, -10, -10, -10};
    int previousPeek = 0;
    struct UpgradeFlight { int seat, id, slot, previous; float at, x, y; };
    std::vector<UpgradeFlight> upgrades;
    void tiles(float x, float y, float w, float h, bool interactive);
    void skillDetail(int slot, int which, bool full);
    void previews();
    void stopControls();
    void shock(float x, float y, float age, float radius, sf::Color tint);
    int slotFor(const std::string &id);
    bool upgraded(int slot, bool ownOnly = false);
    bool upgradedFor(int slot, int seat);
    GameAudio audio;
    bool opponent = false;
    float switchedAt = -10;
    int viewing() const;
    void switchPanel(bool other);
    void phaseHeader();
    void effectPanel(const Cards &dice);
    void phaseTip();
    std::string prompt();
    void soundControl(float x, float y);
    void skillImage(int slot, float x, float y, float w, float h, bool advanced, int seat = -1);
    int spinBits = 0, featured = 0, zoom = 0, cardScroll = 0;
    std::string announced;
    bool warned = false;
    void resetBattle();
    void observe();
    void gradient(float x, float y, float w, float h, sf::Color top, sf::Color bottom);
    void sparks(float x, float y, float t, sf::Color tint, float power = 1);
    void atmosphere();
    void feedbackLayer();
    void hitFx(int seat, float x, float t);
    void dangerEdges();
    void ultimatePortrait(float age, sf::Color tint);
    void impactPreview(const json &m, float x, float y, float width);
    void journal();
    json publicPeek, reviewedReveal;
    void revealPanel(const json &data, int confirm);
    bool inspectEvent(int index, float x, float y, float w, float h);
    void eventPreview(bool journal);
    void defensePreview(const json &option);
    void choiceHelp(const json &option, float top, float bottom);
    void signature();
    void motion();
    void line(float x, float y, float u, float v, float width, sf::Color color);
    void emblem(std::string key, float x, float y, float size, float angle, float alpha);
    struct HammerPath { float time, from, to; bool recall; };
    std::vector<HammerPath> hammers;
    void hammerLayer(bool compact);
    float revealAt = -10;
    void flipIllusion(int face,float x,float y,float w,float h);
    struct Flight {
        std::string key;
        float start, from, to, y1, y2;
        int delta;
        bool compact = false;
    };
    void abilityFx(bool compact);
    float spellAt[2]{-10,-10}, bombAt[2]{-10,-10}, warpAt[5]{-10,-10,-10,-10,-10};
    void tokenFx(const Flight &f, float x, float y, float p);
    enum class Portrait { Full, Face, Result };
    void art(int id, float x, float y, float w, float h, Portrait framing, int opacity);
    void actionPanel(bool mine);
    void duelStrip();
    void dieTrim(float x, bool moving);
    void healthChart(float age);
    void resultScreen();
    // Screen-print textures are shared by the roster, HUD and card frames.
    sf::Texture dots[2];
    void halftone(float x, float y, float w, float h, int opacity, bool dark = false, bool flip = false);
    void bevel(float x, float y, float w, float h, float skew, sf::Color top, sf::Color bottom);
    void slant(float x, float y, float width, float height, float skew, sf::Color color);
    static float handX(int index, int count);
    void skyline(int hero, float x, float y, float w, float h, int opacity);
    void handMat(int count);
    void cardStage(int hero);
    void dialogPlate(float x, float y, float w, float h);
    enum Glyph { Hand, Deck, Upgrade, DiscardPile, Expand, Book, Journal, Exit, Lock };
    void glyph(Glyph kind, float x, float y, float scale, sf::Color color);
    bool iconButton(Glyph kind, std::string label, float x, float y, float w, float h, int count=-1,
                    const BattleTheme *colors=nullptr);
    std::string tooltip;
    void hint(std::string label);
    void trackChanges();
    float castAt = -10, saleAt = -10, playX = 0, playY = 0, saleX = 0, saleY = 0;
    int castHero = 0, saleSeat = 0, saleId = 0;
    bool finale = false;
#ifdef __EMSCRIPTEN__
    int castSlot = -1, castForm = 0;
    bool castAfterChoice = false;
#endif
    std::string castName;
    std::vector<Flight> flights;
    int pinned = -1;
    void reel(int index, int face, float x);
    void tray(int i, float x);
    void trayFull(int i);
    void guide();
    void token(const json &s, float x, float y, float size);
    std::vector<std::pair<std::string, std::string>> statusNames;
    std::string hotStatus;
    int hotOwner = -1;
    bool hotButton = false;
    void rawText(const std::string &s, float x, float y, int size, sf::Color color, bool strong = false,
                 float width = 0, bool centered = false);
    void statusHint();
    bool targetButton(const json &move, float x, float y);
    void choicePreview(const json &move);
    int namedCard(const std::string &title) const;
    bool hasSealPanel() const;
    int choiceShift(int count) const;
    void sealChoices(const std::vector<int> &ids);
    struct CardTile {
        int id;
        Cards moves;
    };
    struct CardMenu {
        std::vector<CardTile> tiles;
        Cards other;
        bool reveal = false;
        sf::FloatRect tileRect(int index) const;
        sf::FloatRect otherRect(int index) const;
        static sf::FloatRect confirmRect(int index, int count);
    };
    int pickedCard = -1, otherPage = 0, cardWheel = 0;
    CardMenu cardMenu(const Cards &ids) const;
    void pickCard(const CardMenu &menu);
    void choiceTick(float x, float y);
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
    int heroOf(int seat = -1) const;
    std::string card(int id, int seat = -1);
    std::string board(int seat = -1);
    std::string die(int value, int index);
    std::string guidePath(bool back);
    std::map<int, sf::Image> sheets;
    int featuredBy = 0;
    void decisions();
    void lobby();
    int selectedSeries = 0; // Local navigation only, independent of either player's hero lock.
    void selection();
    void selectionKey(sf::Keyboard::Key key);
    std::map<int, sf::Texture> portraits;
    int shown[2]{-1, -1};
    bool ready[2]{};
    float pickedAt[2]{};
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
