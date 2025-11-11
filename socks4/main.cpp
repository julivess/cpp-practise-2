#include <iostream>
#include <cactus/cactus.h>
#include "socks4.h"

void Socks4() {
    std::vector<Proxy> proxies(2);
    proxies[0].username = "prime";
    proxies[0].proxy_address = {"cpp-cactus-25.ru", 12000, true};
    proxies[1] = {{"4.4.4.4", 80}, "prime"};
    cactus::SocketAddress endpoint{"8.8.8.8", 443};
    auto conn = DialProxyChain(proxies, endpoint);
    std::cout << conn->ReadAllToString() << "\n";
}

int main() {
    cactus::Scheduler{}.Run(Socks4);
}
