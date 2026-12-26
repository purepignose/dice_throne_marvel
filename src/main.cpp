#include "ui/ui.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#if defined(PANTHER_PLAYTEST)
#include "../tests/playtest.inc"
#elif defined(PANTHER_TEST)
#include "../tests/check.cpp"
#else
int main() try {
    wchar_t folder[32768]{};
    if (GetModuleFileNameW(nullptr, folder, 32768))
        std::filesystem::current_path(std::filesystem::path(folder).parent_path());
    auto desktop = sf::VideoMode::getDesktopMode();
    unsigned w = std::min({1440u, desktop.width - 64, (desktop.height - 108) * 8 / 5});
    sf::RenderWindow win(sf::VideoMode(w, w * 5 / 8), "Panther  /  Dice Throne", sf::Style::Default);
    win.setFramerateLimit(60);
    win.setKeyRepeatEnabled(false);
    Link link;
    UI ui(win, link);
    sf::View view(sf::FloatRect(0, 0, 1440, 900));
    while (win.isOpen()) {
        link.poll();
        sf::Event e;
        while (win.pollEvent(e)) {
            if (e.type == sf::Event::Closed) {
                win.close();
                return 0;
            }
            if (e.type == sf::Event::Resized && e.size.width && e.size.height) {
                float r = e.size.width * 900.f / e.size.height / 1440;
                view.setViewport(r > 1 ? sf::FloatRect((1 - 1 / r) / 2, 0, 1 / r, 1)
                                       : sf::FloatRect(0, (1 - r) / 2, 1, r));
            }
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
                ui.clicked = true;
                ui.mouse = win.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y}, view);
            }
            if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left) {
                ui.released = true;
                ui.drop = win.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y}, view);
            }
            if (e.type == sf::Event::LostFocus)
                ui.drag = -1;
            ui.key(e);
        }
        win.setView(view);
        if (!ui.clicked)
            ui.mouse = win.mapPixelToCoords(sf::Mouse::getPosition(win), view);
        ui.frame();
        win.display();
    }
    return 0;
} catch (const std::exception &ex) {
    std::ofstream("panther-error.log") << ex.what();
    return 1;
}
#endif
