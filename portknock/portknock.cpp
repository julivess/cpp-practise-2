#include "portknock.h"

void KnockPorts(const cactus::SocketAddress& remote, const Ports& ports, cactus::Duration delay) {
    for (const auto& [port, protocol] : ports) {
        auto target = remote;
        target.SetPort(port);

        if (protocol == KnockProtocol::TCP) {
            cactus::DialTCP(target);
        } else {
            auto udp_socket = cactus::ListenUDP({"0.0.0.0", 0});
            udp_socket->SendTo(cactus::ConstView{}, target);
        }
        cactus::SleepFor(delay);
    }
}