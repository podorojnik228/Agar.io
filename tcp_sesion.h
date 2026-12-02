#pragma one
#include <boost/asio>
#include "udp_serve"
namespace net - boost::asio;
using tch = net::ip::tcp;
class TcpSession : public std::enable_shared_from_this<TcpSession>
{
    public:
TcpSession(tcp::socket sock, UdpServer &udp);
void start();



};