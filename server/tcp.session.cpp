#include "tcp_session.h"
#include "protocol.hpp"

#include <iostream>

TcpSession::TcpSession(tcp::socket sock, UdpServer& udp, World& world)
    : sock_(std::move(sock)), udp_(udp), world_(world) {}

TcpSession::~TcpSession() {
    // Если игрок был создан, удаляем его из мира и UDP-карты.
    if (joined_) {
        world_.remove_player(player_id_);
        udp_.unregister_client(player_id_);
    }
}

void TcpSession::start() {
    do_read_header();
}

void TcpSession::close() {
    if (closed_) return;
    closed_ = true;
    boost::system::error_code ec;
    sock_.shutdown(tcp::socket::shutdown_both, ec);
    sock_.close(ec);
}

void TcpSession::async_write(std::vector<std::uint8_t> data) {
    if (closed_) return;
    if (writing_) return; // одна запись за раз

    outgoing_ = std::move(data);
    writing_ = true;
    auto self = shared_from_this();
    net::async_write(
        sock_, net::buffer(outgoing_),
        [self](boost::system::error_code ec, std::size_t) {
            self->writing_ = false;
            if (ec) self->close();
        });
}

void TcpSession::do_read_header() {
    if (closed_) return;
    auto self = shared_from_this();
    net::async_read(
        sock_, net::buffer(hdr_, 3),
        [self](boost::system::error_code ec, std::size_t) {
            if (ec) {
                self->close();
                return;
            }
            std::uint8_t type = self->hdr_[0];
            std::uint16_t len = static_cast<std::uint16_t>(self->hdr_[1] | (self->hdr_[2] << 8));
            if (len > protocol::kMaxBody) {
                self->close();
                return;
            }
            self->do_read_body(type, len);
        });
}

void TcpSession::do_read_body(std::uint8_t type, std::uint16_t len) {
    body_.resize(len);
    if (len == 0) {
        handle_message(type);
        do_read_header();
        return;
    }
    auto self = shared_from_this();
    net::async_read(
        sock_, net::buffer(body_),
        [self, type](boost::system::error_code ec, std::size_t) {
            if (ec) {
                self->close();
                return;
            }
            self->handle_message(type);
            if (!self->closed_) self->do_read_header();
        });
}

void TcpSession::handle_message(std::uint8_t type) {
    using protocol::TcpMsgType;
    auto msg = static_cast<TcpMsgType>(type);

    if (msg == TcpMsgType::Join && !joined_) {
        // Создаём игрока в мире.
        player_id_ = world_.add_player(Vector2{0.f, 0.f});
        joined_ = true;
        // Отправляем Welcome с id.
        async_write(protocol::make_welcome(player_id_));
        return;
    }

    if (msg == TcpMsgType::Input && joined_) {
        if (auto dir = protocol::read_input(body_)) {
            world_.set_direction(player_id_, *dir);
        }
        return;
    }

    if (msg == TcpMsgType::Leave && joined_) {
        close();
    }
}