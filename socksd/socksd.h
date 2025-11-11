#pragma once

#include <memory>

#include "iostream"
#include <cactus/cactus.h>

class SocksServer {
public:
    explicit SocksServer(const cactus::SocketAddress&);
    void Serve();
    const cactus::SocketAddress& GetAddress() const;

private:
    std::unique_ptr<cactus::IListener> lsn_;
    cactus::ServerGroup group_;
};
