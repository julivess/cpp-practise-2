#include "socksd.h"

namespace {

struct Socks4Request {
    uint8_t version;
    uint8_t command;
    uint16_t port;
    uint32_t ip;
};

struct Socks4Reply {
    uint8_t null_byte = 0;
    uint8_t status;
    uint16_t port = 0;
    uint32_t ip = 0;
};

void HandleClient(std::shared_ptr<cactus::IConn> client) {
    try {
        Socks4Request request;
        client->ReadFull(cactus::View(request));
        if (request.version != 4 || request.command != 1) {
            Socks4Reply reply{0, 91, 0, 0};
            client->Write(cactus::View(reply));
            return;
        }

        std::vector<char> user_id;
        char ch;
        while (user_id.size() <= 256) {
            client->ReadFull(cactus::View(ch));
            if (ch == '\0') {
                break;
            }
            user_id.push_back(ch);
        }

        if (user_id.size() > 256) {
            Socks4Reply reply{0, 91, 0, 0};
            client->Write(cactus::View(reply));
            return;
        }

        uint32_t ip = request.ip;
        uint8_t* ip_bytes = reinterpret_cast<uint8_t*>(&ip);
        std::string host = std::to_string(ip_bytes[0]) + "." + std::to_string(ip_bytes[1]) + "." +
                           std::to_string(ip_bytes[2]) + "." + std::to_string(ip_bytes[3]);
        uint16_t port = ntohs(request.port);

        cactus::SocketAddress dest_addr(host, port);
        auto dest_conn = cactus::DialTCP(dest_addr);

        Socks4Reply reply{0, 90, 0, 0};
        client->Write(cactus::View(reply));

        cactus::WaitGroup wg;

        wg.Spawn([client = client.get(), dest_conn = dest_conn.get()] {
            std::array<char, 4096> buffer;
            while (true) {
                auto read = client->Read(cactus::View(buffer));
                if (read == 0) {
                    dest_conn->CloseWrite();
                    break;
                }
                dest_conn->Write(cactus::View(buffer.data(), read));
            }
        });

        wg.Spawn([client = client.get(), dest_conn = dest_conn.get()] {
            std::array<char, 4096> buffer;
            while (true) {
                auto read = dest_conn->Read(cactus::View(buffer));
                if (read == 0) {
                    client->CloseWrite();
                    break;
                }
                client->Write(cactus::View(buffer.data(), read));
            }
        });

        wg.Wait();

    } catch (const cactus::EOFException&) {
        return;
    } catch (const std::exception& e) {

        try {
            Socks4Reply reply{0, 91, 0, 0};
            client->Write(cactus::View(reply));
        } catch (...) {
        }
    }
}
}  // namespace

SocksServer::SocksServer(const cactus::SocketAddress& at) : lsn_(cactus::ListenTCP(at)) {
}

void SocksServer::Serve() {
    while (true) {
        std::shared_ptr<cactus::IConn> client = lsn_->Accept();
        group_.Spawn([client = std::move(client)]() mutable { HandleClient(client); });
    }
}

const cactus::SocketAddress& SocksServer::GetAddress() const {
    return lsn_->Address();
}