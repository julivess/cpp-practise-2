#include "portscan.h"

#include <atomic>
#include <ranges>
#include <iostream>

Ports ScanPorts(const cactus::SocketAddress& remote, uint16_t start, uint16_t end,
                cactus::Duration timeout) {
    cactus::SocketAddress target_remote = remote;
    Ports result;
    for (uint16_t port : std::views::iota(start, end)) {
        target_remote.SetPort(port);
        try {
            cactus::TimeoutGuard guard(timeout);
            cactus::DialTCP(target_remote);
            result.emplace_back(port, PortState::OPEN);
        } catch (const cactus::TimeoutException&) {
            result.emplace_back(port, PortState::TIMEOUT);
        } catch (...) {
            result.emplace_back(port, PortState::CLOSED);
        }
    }
    return result;
}