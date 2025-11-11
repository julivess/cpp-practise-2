#include "fanout.h"
#include <cactus/cactus.h>
#include <iostream>

void FonoutSecretic() {
    cactus::SocketAddress adres("cpp-cactus-25.ru", 13000, true);

    std::cout << Fanout(adres);
}

int main() {
    cactus::Scheduler{}.Run(FonoutSecretic);
}
