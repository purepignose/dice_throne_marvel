#pragma once
#include "rematch.h"
#include <SFML/Network.hpp>
#include <array>
#include <memory>
#include <string>
#include <chrono>

struct Link {
#ifdef PANTHER_TEST
    unsigned short port = 47827;
#else
    static constexpr unsigned short port = 47826;
#endif
    static constexpr sf::Uint32 protocol = 0x4250310E;
    enum Pick { Browse = -10, Lock = -11, Unlock = -12 };
    static constexpr int panther = 4, rosterSize = HeroCount;
    std::array<int, 2> cursor{panther, panther};
    std::array<bool, 2> locked{};
    bool selecting() const { return state.is_object() && state.value("selecting", false); }
    json view(int seat) const {
        if (game)
            return rematch.view(*game, seat);
        return {{"selecting", true}, {"me", seat}, {"cursor", cursor}, {"locked", locked}};
    }
    void pick(int seat, int command, int id) {
        if (command == Unlock)
            locked[seat] = false;
        else if (!locked[seat] && command == Browse && id >= 0 && id < rosterSize)
            cursor[seat] = id;
        else if (command == Lock && cursor[seat] == id && playable(id)) {
            locked[seat] = true;
            if (locked[0] && locked[1])
                game = std::make_unique<Game>(cursor[0], cursor[1]);
        }
    }
    sf::TcpListener listener;
    sf::TcpSocket peer;
    std::unique_ptr<Game> game;
    Rematch rematch;
    json state;
    sf::Uint32 rev = 0;
    // TCP 按序传输。房主主动同步的选人变化不能解除客端正在等待的操作。
    sf::Uint32 requests = 0;
    bool host = false, waiting = false, online = false, pending = false;
    std::string error, ip;
    void close(std::string why = "") {
        peer.disconnect();
        listener.close();
        game.reset();
        rematch = {};
        cursor.fill(panther);
        locked.fill(false);
        state = nullptr;
        online = waiting = pending = host = false;
        error = why;
        rev = requests = 0;
    }
    void open() {
        close();
        if (listener.listen(port) != sf::Socket::Done) {
            error = "无法开房，请检查端口是否被占用";
            return;
        }
        ip = sf::IpAddress::getLocalAddress().toString();
        listener.setBlocking(false);
        host = waiting = true;
    }
    void join(const std::string &addr) {
        close();
        if (addr.empty() || addr == "0.0.0.0" || addr.find_first_not_of("0123456789.") != std::string::npos ||
            sf::IpAddress(addr) == sf::IpAddress::None ||
            peer.connect(sf::IpAddress(addr), port, sf::seconds(3)) != sf::Socket::Done) {
            error = "连接失败，请检查房主 IP 和防火墙";
            return;
        }
        peer.setBlocking(false);
        online = pending = true;
    }
    bool send(sf::Packet &packet) {
        // 同一 packet 在 Partial 时必须继续传输，不能从头重复发送
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        do {
            auto status = peer.send(packet);
            if (status == sf::Socket::Done)
                return true;
            if (status != sf::Socket::Partial && status != sf::Socket::NotReady)
                break;
            sf::sleep(sf::milliseconds(2));
        } while (std::chrono::steady_clock::now() < deadline);
        close("发送中断，请重新开房");
        return false;
    }
    void sync() {
        state = view(0);
        sf::Packet packet;
        packet << protocol << ++rev << requests << view(1).dump();
        send(packet);
    }
    void move(int index, int mask = 0) {
        if (!online || pending)
            return;
        if (host) {
            if (!game) {
                pick(0, index, mask);
                sync();
            } else if (game->phase == Over) {
                rematch.respond(0, index, game, locked);
                sync();
            } else if (index >= 0 && game->act(0, index, mask))
                sync();
        } else {
            sf::Packet packet;
            packet << protocol << rev << sf::Int32(index) << sf::Int32(mask);
            ++requests;
            pending = send(packet);
        }
    }
    void poll() {
        if (waiting && listener.accept(peer) == sf::Socket::Done) {
            listener.close();
            waiting = false;
            online = true;
            peer.setBlocking(false);
            sync();
        }
        if (!online)
            return;
        sf::Packet packet;
        auto status = peer.receive(packet);
        if (status == sf::Socket::NotReady || status == sf::Socket::Partial)
            return;
        if (status != sf::Socket::Done) {
            if (!state.is_null() && state["phase"] == Over) {
                online = false;
                peer.disconnect();
                return;
            }
            close("对方已离开，连接已结束");
            return;
        }
        sf::Uint32 version, n;
        if (!(packet >> version >> n) || version != protocol) {
            close("双方游戏版本不一致");
            return;
        }
        if (host) {
            sf::Int32 index, mask;
            if (!(packet >> index >> mask)) {
                close("操作包无效");
                return;
            }
            ++requests;
            // 双方在选人阶段独立移动，允许另一端同时更新。
            if (!game)
                pick(1, index, mask);
            else if (n == rev && game->phase == Over)
                rematch.respond(1, index, game, locked);
            else if (n == rev && index >= 0)
                game->act(1, index, mask);
            sync();
        } else {
            std::string body;
            sf::Uint32 acknowledged;
            if (!(packet >> acknowledged >> body) || body.size() > 65536) {
                close("局面包无效");
                return;
            }
            auto next = json::parse(body, nullptr, false);
            if (!next.is_object() || !next.contains("me") || next["me"] != 1 ||
                (next.contains("selecting")
                     ? (next["selecting"] != true || !next.contains("cursor") || next["cursor"].size() != 2 ||
                        !next.contains("locked") || next["locked"].size() != 2)
                     : (!next.contains("heroes") || next["heroes"].size() != 2 || !next.contains("players") ||
                        next["players"].size() != 2 || !next.contains("moves") ||
                        !next["moves"].is_array()))) {
                close("局面包无效");
                return;
            }
            state = std::move(next);
            rev = n;
            pending = acknowledged != requests;
        }
    }
};
