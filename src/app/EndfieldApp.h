#pragma once
#include "../GameState.h"
#include "../platform/Platform.h"
#include "../services/RequestRouter.h"
#include "../services/WebServer.h"
#include <iostream>
#include <memory>
#include <string>

/**
 * EndfieldApp
 *
 * 整個 C++ 程式的入口物件。
 *
 * main() 只需要：
 *   EndfieldApp app(argc, argv);
 *   return app.run();
 *
 * 這樣可以讓主程式符合 OOP 精神：
 * 1. main 不處理細節
 * 2. App 負責組合各物件
 * 3. Router / Server / GameState 各自負責自己的功能
 */
class EndfieldApp {
public:
    EndfieldApp(int argc, char** argv)
        : argc_(argc),
          argv_(argv) {}

    int run() {
        Platform::setupConsole();

        if (!Platform::setupNetwork()) {
            std::cerr << "Network initialization failed\n";
            return 1;
        }

        const std::string applicationRoot = Platform::executableDirectory(argv_[0]);

        GameState gameState;
        RequestRouter router(applicationRoot, gameState);
        WebServer server(port_, router);

        if (!server.start()) {
            Platform::cleanupNetwork();
            return 1;
        }

        Platform::openBrowser(port_);
        server.runForever();

        Platform::cleanupNetwork();
        return 0;
    }

private:
    int argc_;
    char** argv_;
    int port_ = 8080;
};
