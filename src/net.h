#pragma once
#include "core/game.h"
#include <SFML/Network.hpp>
#include <memory>
#include <string>
#include <chrono>

struct Link {
#ifdef PANTHER_TEST
    static constexpr unsigned short port = 47827;
#else
    static constexpr unsigned short port = 47826;
#endif
    static constexpr sf::Uint32 protocol = 0x42503106;
    sf::TcpListener listener;
    sf::TcpSocket peer;
    std::unique_ptr<Game> game;
    json state;
    sf::Uint32 rev = 0;
    bool host = false, waiting = false, online = false, pending = false;
    std::string error, ip;
    void close(std::string why = "") {
        peer.disconnect();
        listener.close();
        game.reset();
        state = nullptr;
        online = waiting = pending = host = false;
        error = why;
        rev = 0;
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
        state = game->view(0);
        sf::Packet packet;
        packet << protocol << ++rev << game->view(1).dump();
        send(packet);
    }
    void move(int index, int mask = 0) {
        if (!online || pending)
            return;
        if (host) {
            if (game->act(0, index, mask))
                sync();
        } else {
            sf::Packet packet;
            packet << protocol << rev << sf::Int32(index) << sf::Int32(mask);
            pending = send(packet);
        }
    }
    void poll() {
        if (waiting && listener.accept(peer) == sf::Socket::Done) {
            listener.close();
            waiting = false;
            online = true;
            peer.setBlocking(false);
            game = std::make_unique<Game>();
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
            if (n == rev)
                game->act(1, index, mask);
            sync();
        } else {
            std::string body;
            if (!(packet >> body) || body.size() > 65536) {
                close("局面包无效");
                return;
            }
            state = json::parse(body);
            rev = n;
            pending = false;
        }
    }
};
