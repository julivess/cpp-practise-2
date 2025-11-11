#include "fanout.h"
#include <vector>
#include <ranges>

std::string Fanout(const cactus::SocketAddress& address) {
    auto conn = cactus::DialTCP(address);
    size_t size;
    conn->ReadFull(cactus::View(size));
    std::vector<size_t> tokens(size);
    conn->ReadFull(cactus::View(tokens));
    auto start_port = address.GetPort();
    std::vector<std::unique_ptr<cactus::IConn>> iconn;

    cactus::SocketAddress addres_socket = address;

    for (uint16_t port : std::views::iota(start_port + 1u, start_port + size + 1u)) {
        addres_socket.SetPort(port);

        iconn.emplace_back(cactus::DialTCP(addres_socket));
        iconn.back()->Write(cactus::View(tokens[port - 1 - start_port]));
    }
    size_t summ_secret = 0;
    for (auto& connect : iconn) {
        size_t currect_secret;
        connect->ReadFull(cactus::View(currect_secret));
        summ_secret += currect_secret;
    }

    conn->Write(cactus::View(summ_secret));

    return conn->ReadAllToString();
}
