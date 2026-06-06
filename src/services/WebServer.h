#pragma once
#include "RequestRouter.h"
#include "../platform/Platform.h"

#ifdef _WIN32
  #ifndef CLOSE_SOCKET
    #define CLOSE_SOCKET(s) closesocket(s)
  #endif
  #ifndef SOCK_T
    #define SOCK_T SOCKET
  #endif
  #ifndef INVALID_SOCK
    #define INVALID_SOCK INVALID_SOCKET
  #endif
  typedef int socklen_t;
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  #ifndef CLOSE_SOCKET
    #define CLOSE_SOCKET(s) close(s)
  #endif
  #ifndef SOCK_T
    #define SOCK_T int
  #endif
  #ifndef INVALID_SOCK
    #define INVALID_SOCK (-1)
  #endif
#endif

#include <iostream>
#include <string>
#include <thread>

/**
 * WebServer
 *
 * 負責 socket server：
 * 1. 建立 server socket
 * 2. listen 指定 port
 * 3. 每個 client 用 thread 處理
 * 4. 將 request 交給 RequestRouter
 */
class WebServer {
public:
    WebServer(int port, RequestRouter& router)
        : port_(port),
          router_(router) {}

    bool start() {
        serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket_ == INVALID_SOCK) {
            std::cerr << "Cannot create socket\n";
            return false;
        }

        int opt = 1;
        setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        address.sin_port = htons(port_);

        if (bind(serverSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
            std::cerr << "Bind failed. Port may already be used: " << port_ << "\n";
            CLOSE_SOCKET(serverSocket_);
            return false;
        }

        if (listen(serverSocket_, 16) < 0) {
            std::cerr << "Listen failed\n";
            CLOSE_SOCKET(serverSocket_);
            return false;
        }

        std::cout << "Server running at http://localhost:" << port_ << "\n";
        return true;
    }

    void runForever() {
        while (true) {
            sockaddr_in clientAddress{};
            socklen_t clientLength = sizeof(clientAddress);

            SOCK_T client = accept(serverSocket_,
                                   reinterpret_cast<sockaddr*>(&clientAddress),
                                   &clientLength);

            if (client == INVALID_SOCK) {
                continue;
            }

            std::thread(&WebServer::handleClient, this, client).detach();
        }
    }

private:
    int port_;
    RequestRouter& router_;
    SOCK_T serverSocket_ = INVALID_SOCK;

    void handleClient(SOCK_T client) {
        char buffer[65536];
        int received = recv(client, buffer, sizeof(buffer), 0);

        if (received <= 0) {
            CLOSE_SOCKET(client);
            return;
        }

        std::string rawRequest(buffer, buffer + received);
        HttpRequest request = HttpRequest::parse(rawRequest);
        HttpResponse response = router_.route(request);
        std::string serialized = response.serialize();

        send(client, serialized.c_str(), static_cast<int>(serialized.size()), 0);
        CLOSE_SOCKET(client);
    }
};
