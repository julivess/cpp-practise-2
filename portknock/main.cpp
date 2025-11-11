#include "portknock.h"
#include <iostream>

void kno() {
    cactus::SocketAddress address{"cpp-cactus-25.ru", 8080, true};
    for (uint16_t port: {10001, 10022, 10003}) {
        address.SetPort(port);
        cactus::DialTCP(address);

    }
    address.SetPort(10080);
    auto conn = cactus::DialTCP(address);
    auto response = conn->ReadAllToString();
    std::cout<<response<<"\n";
}

int main() {
    cactus::Scheduler{}.Run(kno);
}
