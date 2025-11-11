#include "socks4.h"
#include <vector>
#include <ranges>

void Sock4Connect(cactus::IConn* conn, const cactus::SocketAddress& endpoint,
                  const std::string& user) {
    std::vector<uint8_t> request;
    request.emplace_back(0x04);
    request.emplace_back(0x01);
    uint16_t port = endpoint.GetPort();
    request.emplace_back(static_cast<uint8_t>((port >> 8) & 0xFF));
    request.emplace_back(static_cast<uint8_t>(port & 0xFF));
    request.emplace_back(static_cast<uint8_t>(endpoint.GetIp()));
    request.emplace_back(static_cast<uint8_t>(endpoint.GetIp() >> 8));
    request.emplace_back(static_cast<uint8_t>(endpoint.GetIp() >> 16));
    request.emplace_back(static_cast<uint8_t>(endpoint.GetIp() >> 24));
    request.insert(request.end(), user.begin(), user.end());
    request.emplace_back(0x00);
    conn->Write(
        cactus::ConstView{reinterpret_cast<const std::byte*>(request.data()), request.size()});

    std::vector<uint8_t> response(8);
    size_t bytes_read = conn->Read(cactus::View(response));

    if (bytes_read != 8) {
        throw std::runtime_error("Invalid SOCKS4 response size");
    }

    if (response[0] != 0x00) {
        throw std::runtime_error("Invalid SOCKS4 response version");
    }

    if (response[1] != 0x5a) {
        throw std::runtime_error("SOCKS4 connection failed");
    }
}

std::unique_ptr<cactus::IConn> DialProxyChain(const std::vector<Proxy>& proxies,
                                              const cactus::SocketAddress& endpoint) {
    if (proxies.empty()) {
        return cactus::DialTCP(endpoint);
    }

    auto conn = cactus::DialTCP(proxies[0].proxy_address);

    for (size_t ind : std::views::iota(1uz, proxies.size())) {
        Sock4Connect(conn.get(), proxies[ind].proxy_address, proxies[ind - 1].username);
    }
    Sock4Connect(conn.get(), endpoint, proxies.back().username);
    return conn;
}