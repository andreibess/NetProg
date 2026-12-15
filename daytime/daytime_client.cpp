#define _POSIX_C_SOURCE 200112L

#include <iostream>
#include <string>
#include <vector>
#include <utility>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netdb.h>

class DaytimeClient {
public:
    using Endpoint = std::pair<std::string, std::string>; // (host, port)

    explicit DaytimeClient(const std::vector<Endpoint>& endpoints,
                           int timeoutSec = 5)
    : endpoints_(endpoints), timeoutSec_(timeoutSec) {}

    // Опрашивает все адреса из вектора, для каждого выводит адрес и время.
    void run() const {
        for (const auto& [host, port] : endpoints_) {
            queryOne(host, port);
        }
    }

private:
    std::vector<Endpoint> endpoints_;
    int timeoutSec_;

    void queryOne(const std::string& host, const std::string& port) const {
        std::cout << "=== " << host << ":" << port << " ===\n";

        addrinfo hints{};
        hints.ai_family   = AF_UNSPEC;
        hints.ai_socktype = SOCK_DGRAM;
        hints.ai_protocol = IPPROTO_UDP;

        addrinfo* res = nullptr;
        int rc = getaddrinfo(host.c_str(), port.c_str(), &hints, &res);
        if (rc != 0) {
            std::cerr << "  getaddrinfo: " << gai_strerror(rc) << "\n";
            return;
        }

        int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (sockfd < 0) {
            perror("  socket");
            freeaddrinfo(res);
            return;
        }

        timeval tv{timeoutSec_, 0};
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        char msg = '\0';
        if (sendto(sockfd, &msg, 0, 0, res->ai_addr, res->ai_addrlen) < 0) {
            perror("  sendto");
            close(sockfd);
            freeaddrinfo(res);
            return;
        }

        char buf[1024];
        sockaddr_storage from{};
        socklen_t fromlen = sizeof(from);
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf) - 1, 0,
                             reinterpret_cast<sockaddr*>(&from), &fromlen);
        if (n < 0) {
            perror("  recvfrom");
            close(sockfd);
            freeaddrinfo(res);
            return;
        }
        buf[n] = '\0';

        std::cout << "  " << host << ":" << port << " -> ";
        std::cout << buf;
        if (n == 0 || buf[n - 1] != '\n') std::cout << '\n';

        close(sockfd);
        freeaddrinfo(res);
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2 || (argc - 1) % 2 != 0) {
        std::cerr << "Usage: " << argv[0]
        << " <host> <port> [<host> <port> ...]\n";
        std::cerr << "Example: " << argv[0]
        << " 172.16.40.1 13 time.nist.gov 13\n";
        return 1;
    }

    std::vector<DaytimeClient::Endpoint> endpoints;
    for (int i = 1; i + 1 < argc; i += 2) {
        endpoints.emplace_back(argv[i], argv[i + 1]);
    }

    DaytimeClient client(endpoints);
    client.run();
    return 0;
}
