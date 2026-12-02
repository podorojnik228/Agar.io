#include "tcp_session.h"
#include "udp_server.h"
#include "world.hpp"
#include "protocol.hpp"

#include <boost/asio.hpp>
#include <chrono>
#include <iostream>
#include <memory>
#include <functional>

namespace net = boost::asio;
using tcp = net::ip::tcp;

int main() {
    const uint16_t tcp_port = 9002;
    const uint16_t udp_port = 9003;

    try {
        net::io_context io;

        // Мир создаём на стеке. Он живёт весь run().
        World world;

        // UDP-сервер — shared_ptr, потому что его колбэки держат self.
        auto udp = std::make_shared<UdpServer>(io, udp_port);
        udp->start();

        // TCP-акцептор на стеке.
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), tcp_port));

        // Рекурсивная лямбда для accept.
        std::function<void()> do_accept;
        do_accept = [&]() {
            acceptor.async_accept([&](boost::system::error_code ec, tcp::socket sock) {
                if (!ec) {
                    // Создаём сессию и запускаем.
                    // Захват & здесь опасен: сессия может жить дольше, чем лямбда.
                    // Но студент может этого не знать.
                    std::make_shared<TcpSession>(std::move(sock), *udp, world)->start();
                }
                do_accept(); // снова ждём
            });
        };
        do_accept();

        // Таймер для тиков мира.
        net::steady_timer timer(io);
        std::function<void()> on_tick;
        on_tick = [&]() {
            timer.expires_after(std::chrono::milliseconds(16)); // ~60 fps
            timer.async_wait([&](boost::system::error_code ec) {
                if (ec) return;
                world.tick(0.016f);
                udp->broadcast(protocol::make_snapshot(world.snapshot()));
                on_tick();
            });
        };
        on_tick();

        std::cout << "Server started on TCP " << tcp_port << ", UDP " << udp_port << "\n";
        io.run(); // <-- критично! Без этого ничего не работает.
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << "\n";
        return 1;
    }
    return 0;
}