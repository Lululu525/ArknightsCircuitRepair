#pragma once

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #include <shellapi.h>
#else
  #include <filesystem>
  #include <cstdlib>
#endif

#include <string>

/**
 * Platform
 *
 * 負責所有和作業系統有關的事情：
 * 1. Windows console UTF-8 設定
 * 2. WinSock 初始化與清理
 * 3. 取得執行檔所在資料夾
 * 4. 開啟瀏覽器
 *
 * 這樣主程式就不需要直接處理 #ifdef _WIN32。
 */
class Platform {
public:
    static void setupConsole() {
#ifdef _WIN32
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);
#endif
    }

    static bool setupNetwork() {
#ifdef _WIN32
        WSADATA wsa{};
        return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
        return true;
#endif
    }

    static void cleanupNetwork() {
#ifdef _WIN32
        WSACleanup();
#endif
    }

    static std::string executableDirectory(const char* argv0) {
#ifdef _WIN32
        char buffer[MAX_PATH] = {};
        GetModuleFileNameA(NULL, buffer, MAX_PATH);

        std::string path(buffer);
        for (char& ch : path) {
            if (ch == '\\') ch = '/';
        }

        const auto pos = path.find_last_of('/');
        return pos == std::string::npos ? "." : path.substr(0, pos);
#else
        try {
            return std::filesystem::canonical(argv0).parent_path().string();
        } catch (...) {
            return ".";
        }
#endif
    }

    static void openBrowser(int port) {
        const std::string url = "http://localhost:" + std::to_string(port);

#ifdef _WIN32
        ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
#elif defined(__APPLE__)
        std::system(("open " + url + " &").c_str());
#else
        std::system(("xdg-open " + url + " 2>/dev/null &").c_str());
#endif
    }
};
