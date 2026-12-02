#pragma once

#include "net.hpp"
#include "udp_server.h"
#include "world.hpp"

#include <memory>
#include <vector>
#include <cstdint>

using tcp = net::ip::tcp;

class UdpServer; // forward declaration
class World;

class TcpSession : public std::enable_shared_from_this<TcpSession> {
public:
    // Сессия — ресурс (сокет). Копировать нельзя.
    TcpSession(const TcpSession&) = delete;
    TcpSession& operator=(const TcpSession&) = delete;
    TcpSession(TcpSession&&) = delete;
    TcpSession& operator=(TcpSession&&) = delete;

    TcpSession(tcp::socket sock, UdpServer& udp, World& world);
    ~TcpSession();

    void start();

private:
    void close();
    void do_read_header();
    void do_read_body(std::uint8_t type, std::uint16_t len);
    void handle_message(std::uint8_t type);
    void async_write(std::vector<std::uint8_t> data);

    tcp::socket sock_;
    UdpServer& udp_;   // ссылка: не владею, только смотрю
    World& world_;     // ссылка: не владею

    std::uint8_t hdr_[3]{};
    std::vector<std::uint8_t> body_;
    std::vector<std::uint8_t> outgoing_;

    bool writing_ = false;
    bool closed_ = false;
    std::uint32_t player_id_ = 0;
    bool joined_ = false;
};