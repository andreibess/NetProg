#define _POSIX_C_SOURCE 200112L
#include <iostream>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <host> [port]\n";
        return 1;
    }
    const char* host = argv[1];
    const char* port = (argc == 3) ? argv[2] : "7";

    addrinfo hints{}, *res = nullptr;
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    int rc = getaddrinfo(host, port, &hints, &res);
    if (rc != 0) {
        std::cerr << "getaddrinfo: " << gai_strerror(rc) << "\n";
        return 1;
    }

    int sockfd = -1;
    for (addrinfo* p = res; p; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd < 0) continue;
        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == 0) break;
        close(sockfd);
        sockfd = -1;
    }
    freeaddrinfo(res);
    if (sockfd < 0) { perror("connect"); return 1; }

    std::string line;
    while (std::getline(std::cin, line)) {
        line += '\n';
        ssize_t sent = send(sockfd, line.data(), line.size(), 0);
        if (sent < 0) { perror("send"); break; }

        std::string reply;
        reply.resize(sent);
        size_t total = 0;
        while (total < static_cast<size_t>(sent)) {
            ssize_t n = recv(sockfd, &reply[total], sent - total, 0);
            if (n <= 0) {
                if (n < 0) perror("recv");
                else std::cerr << "Соединение закрыто сервером\n";
                close(sockfd);
                return 1;
            }
            total += n;
        }
        std::cout << reply << std::flush;
    }

    close(sockfd);
    return 0;
}
