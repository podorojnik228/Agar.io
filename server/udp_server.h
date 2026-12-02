#pragma once

#include "net.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

using udp = net::ip::udp;

class UdpServer : public std::enable_shared_from_this<UdpServer> {
public:
    UdpServer(const UdpServer&) = delete;
    UdpServer& operator=(const UdpServer&) = delete;
    UdpServer(UdpServer&&) = delete;
    UdpServer& operator=(UdpServer&&) = delete;

    UdpServer(net::io_context& ioc, std::uint16_t port);

    void start();
    void register_client(std::uint32_t id, udp::endpoint ep);
    void unregister_client(std::uint32_t id);
    void broadcast(std::vector<std::uint8_t> packet);

private:
    void do_receive();
    void pump_send();

    udp::socket sock_;
    udp::endpoint sender_{};
    std::array<std::uint8_t, 64> recv_{};

    std::mutex mutex_;
    std::unordered_map<std::uint32_t, udp::endpoint> clients_;

    bool sending_ = false;
    std::vector<udp::endpoint> send_queue_;
    std::shared_ptr<std::vector<std::uint8_t>> sending_buf_;
};