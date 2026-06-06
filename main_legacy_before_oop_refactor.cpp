#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #include <shellapi.h>
  #define CLOSE_SOCKET(s) closesocket(s)
  #define SOCK_T SOCKET
  #define INVALID_SOCK INVALID_SOCKET
  typedef int socklen_t;
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  #define CLOSE_SOCKET(s) close(s)
  #define SOCK_T int
  #define INVALID_SOCK (-1)
#endif

#include "src/GameState.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <thread>

// =============================================================
//  Arknights Endfield Circuit Repair
//  main.cpp uses an object-oriented structure, similar to a
//  small desktop game launcher + local web dashboard.
//
//  Main object responsibilities:
//   1. Platform          : OS-dependent startup/browser helpers
//   2. HttpRequest       : Parsed HTTP request model
//   3. HttpResponse      : HTTP response model
//   4. StaticFileService : Serves /web dashboard UI files
//   5. ApiController     : Maps /api routes to GameState actions
//   6. WebServer         : Socket server lifecycle and threading
//   7. EndfieldApp       : Program entry object
// =============================================================

class Platform {
public:
    static void setup_console() {
#ifdef _WIN32
        SetConsoleOutputCP(65001);
        SetConsoleCP(65001);
#endif
    }

    static bool setup_network() {
#ifdef _WIN32
        WSADATA wsa{};
        return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
        return true;
#endif
    }

    static void cleanup_network() {
#ifdef _WIN32
        WSACleanup();
#endif
    }

    static std::string executable_dir(const char* argv0) {
#ifdef _WIN32
        char buf[MAX_PATH] = {};
        GetModuleFileNameA(NULL, buf, MAX_PATH);
        std::string p(buf);
        for (char& c : p) if (c == '\\') c = '/';
        auto last = p.find_last_of('/');
        return last == std::string::npos ? "." : p.substr(0, last);
#else
        try {
            return std::filesystem::canonical(argv0).parent_path().string();
        } catch (...) {
            return ".";
        }
#endif
    }

    static void open_browser(int port) {
        std::string url = "http://localhost:" + std::to_string(port);
#ifdef _WIN32
        ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
#elif defined(__APPLE__)
        system(("open " + url + " &").c_str());
#else
        system(("xdg-open " + url + " 2>/dev/null &").c_str());
#endif
    }
};

class UrlCodec {
public:
    static std::string decode(const std::string& s) {
        std::string out;
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '%' && i + 2 < s.size()) {
                out += static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2]));
                i += 2;
            } else if (s[i] == '+') {
                out += ' ';
            } else {
                out += s[i];
            }
        }
        return out;
    }

private:
    static int hex(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return 0;
    }
};

class FormData {
public:
    static std::map<std::string, std::string> parse(const std::string& body) {
        std::map<std::string, std::string> data;
        std::istringstream ss(body);
        std::string item;
        while (std::getline(ss, item, '&')) {
            auto eq = item.find('=');
            if (eq == std::string::npos) continue;
            data[UrlCodec::decode(item.substr(0, eq))] = UrlCodec::decode(item.substr(eq + 1));
        }
        return data;
    }
};

class FileUtil {
public:
    static std::string read_all(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) return "";
        return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    }

    static std::string content_type(const std::string& path) {
        auto ends = [&](const std::string& e) {
            return path.size() >= e.size() && path.substr(path.size() - e.size()) == e;
        };
        if (ends(".html")) return "text/html; charset=utf-8";
        if (ends(".css"))  return "text/css; charset=utf-8";
        if (ends(".js"))   return "application/javascript; charset=utf-8";
        if (ends(".json")) return "application/json; charset=utf-8";
        if (ends(".png"))  return "image/png";
        if (ends(".jpg") || ends(".jpeg")) return "image/jpeg";
        if (ends(".svg"))  return "image/svg+xml";
        if (ends(".ico"))  return "image/x-icon";
        if (ends(".wav"))  return "audio/wav";
        if (ends(".mp3"))  return "audio/mpeg";
        return "text/plain; charset=utf-8";
    }

    static bool looks_unsafe(const std::string& path) {
        return path.find("..") != std::string::npos;
    }
};

class HttpRequest {
public:
    std::string method;
    std::string path;
    std::string body;

    static HttpRequest parse(const std::string& raw) {
        HttpRequest req;
        std::istringstream stream(raw);
        std::string line;
        std::getline(stream, line);
        std::istringstream first(line);
        std::string url;
        first >> req.method >> url;
        auto query_pos = url.find('?');
        req.path = query_pos == std::string::npos ? url : url.substr(0, query_pos);

        int content_length = 0;
        while (std::getline(stream, line) && line != "\r" && !line.empty()) {
            std::string lower = line;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower.find("content-length:") == 0) {
                try { content_length = std::stoi(line.substr(line.find(':') + 1)); }
                catch (...) { content_length = 0; }
            }
        }
        if (content_length > 0) {
            req.body.resize(content_length);
            stream.read(&req.body[0], content_length);
            req.body = req.body.substr(0, static_cast<size_t>(stream.gcount()));
        }
        return req;
    }
};

class HttpResponse {
public:
    int status = 200;
    std::string content_type = "text/plain; charset=utf-8";
    std::string body;

    static HttpResponse ok(const std::string& b, const std::string& ct = "application/json; charset=utf-8") {
        return {200, ct, b};
    }

    static HttpResponse error(int code, const std::string& message) {
        return {code, "application/json; charset=utf-8", "{\"error\":" + jstr(message) + "}"};
    }

    std::string serialize() const {
        std::ostringstream out;
        out << "HTTP/1.1 " << status << " " << reason(status) << "\r\n"
            << "Content-Type: " << content_type << "\r\n"
            << "Content-Length: " << body.size() << "\r\n"
            << "Access-Control-Allow-Origin: *\r\n"
            << "Connection: close\r\n\r\n"
            << body;
        return out.str();
    }

private:
    static std::string reason(int code) {
        if (code == 200) return "OK";
        if (code == 400) return "Bad Request";
        if (code == 403) return "Forbidden";
        if (code == 404) return "Not Found";
        return "OK";
    }
};

class StaticFileService {
public:
    explicit StaticFileService(std::string root_dir) : web_root(std::move(root_dir)) {}

    HttpResponse serve(const HttpRequest& req) const {
        std::string local_path = req.path;
        if (local_path == "/" || local_path.empty()) local_path = "/index.html";
        if (FileUtil::looks_unsafe(local_path)) return HttpResponse::error(403, "Forbidden");

        std::string full_path = web_root + local_path;
        for (char& c : full_path) if (c == '\\') c = '/';
        std::string data = FileUtil::read_all(full_path);
        if (data.empty()) return {404, "text/plain; charset=utf-8", "Not Found: " + full_path};
        return HttpResponse::ok(data, FileUtil::content_type(full_path));
    }

private:
    std::string web_root;
};

class ApiController {
public:
    ApiController(GameState& state, std::string root) : gs(state), exe_dir(std::move(root)) {}

    HttpResponse handle(const HttpRequest& req) {
        try {
            if (req.path == "/api/levels" && req.method == "GET") {
                return json("{\"levels\":" + levels_json(exe_dir + "/levels") + "}");
            }
            if (req.path == "/api/load" && req.method == "POST") {
                auto form = FormData::parse(req.body);
                if (!form.count("path") || form["path"].empty()) return HttpResponse::error(400, "no path");
                gs.load(form["path"]);
                return json(gs.to_json());
            }
            if (req.path == "/api/load_custom" && req.method == "POST") {
                gs.load_string(req.body, "custom");
                return json(gs.to_json());
            }
            if (req.path == "/api/state" && req.method == "GET") {
                return require_game([&] { return json(gs.to_json()); });
            }
            if (req.path == "/api/place" && req.method == "POST") {
                return require_game([&] {
                    auto form = FormData::parse(req.body);
                    int pid = to_int(form, "pid");
                    int row = to_int(form, "row");
                    int col = to_int(form, "col");
                    if (!gs.try_place(pid, row, col)) gs.message = "Cannot place: cell occupied or out of bounds";
                    return json(gs.to_json());
                });
            }
            if (req.path == "/api/remove" && req.method == "POST") {
                return require_game([&] {
                    auto form = FormData::parse(req.body);
                    gs.try_remove(to_int(form, "pid"));
                    return json(gs.to_json());
                });
            }
            if (req.path == "/api/rotate" && req.method == "POST") {
                return require_game([&] {
                    auto form = FormData::parse(req.body);
                    gs.try_rotate(to_int(form, "pid"));
                    return json(gs.to_json());
                });
            }
            if (req.path == "/api/move" && req.method == "POST") {
                return require_game([&] {
                    auto form = FormData::parse(req.body);
                    gs.try_move(to_int(form, "pid"), to_int(form, "dr"), to_int(form, "dc"));
                    return json(gs.to_json());
                });
            }
            if (req.path == "/api/reset" && req.method == "POST") {
                return require_game([&] { gs.reset(); return json(gs.to_json()); });
            }
            if (req.path == "/api/solve" && req.method == "POST") {
                return require_game([&] { gs.start_solver(); return json("{\"status\":\"started\"}"); });
            }
            return HttpResponse::error(404, "not found");
        } catch (std::exception& e) {
            return HttpResponse::error(400, e.what());
        }
    }

private:
    GameState& gs;
    std::string exe_dir;

    static HttpResponse json(const std::string& body) {
        return HttpResponse::ok(body, "application/json; charset=utf-8");
    }

    static int to_int(const std::map<std::string, std::string>& f, const std::string& key) {
        auto it = f.find(key);
        if (it == f.end()) return 0;
        try { return std::stoi(it->second); }
        catch (...) { return 0; }
    }

    template<typename Fn>
    HttpResponse require_game(Fn fn) {
        if (!gs.board) return HttpResponse::error(400, "no game");
        return fn();
    }
};

class RequestRouter {
public:
    RequestRouter(std::string exe_dir, GameState& state)
        : static_files(std::move(exe_dir) + "/web"), api(state, app_root_from_web(static_files_root_placeholder)) {}

    RequestRouter(const std::string& exe_dir, GameState& state, int)
        : static_files(exe_dir + "/web"), api(state, exe_dir) {}

    HttpResponse route(const HttpRequest& req) {
        if (req.path.find("/api/") == 0) return api.handle(req);
        return static_files.serve(req);
    }

private:
    // The first constructor exists only to keep the class explicitly object-oriented;
    // the application uses the second constructor with the executable root.
    static inline std::string static_files_root_placeholder = "";
    static std::string app_root_from_web(const std::string&) { return "."; }

    StaticFileService static_files;
    ApiController api;
};

class WebServer {
public:
    WebServer(int p, RequestRouter& r) : port(p), router(r) {}

    bool start() {
        server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket == INVALID_SOCK) return false;

        int opt = 1;
#ifdef _WIN32
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(static_cast<unsigned short>(port));
        if (bind(server_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) return false;
        return listen(server_socket, 32) == 0;
    }

    void run_forever() {
        while (true) {
            sockaddr_in client_addr{};
            socklen_t len = sizeof(client_addr);
            SOCK_T client = accept(server_socket, reinterpret_cast<sockaddr*>(&client_addr), &len);
            if (client == INVALID_SOCK) continue;
            std::thread(&WebServer::handle_client, this, client).detach();
        }
    }

private:
    int port;
    RequestRouter& router;
    SOCK_T server_socket = INVALID_SOCK;

    void handle_client(SOCK_T client) {
        std::string raw = receive_all(client);
        if (!raw.empty()) {
            HttpRequest req = HttpRequest::parse(raw);
            std::string response = router.route(req).serialize();
#ifdef _WIN32
            send(client, response.c_str(), static_cast<int>(response.size()), 0);
#else
            send(client, response.c_str(), response.size(), 0);
#endif
        }
        CLOSE_SOCKET(client);
    }

    static std::string receive_all(SOCK_T client) {
        std::string out;
        char buf[8192];
        while (true) {
#ifdef _WIN32
            int n = recv(client, buf, static_cast<int>(sizeof(buf) - 1), 0);
#else
            int n = static_cast<int>(recv(client, buf, sizeof(buf) - 1, 0));
#endif
            if (n <= 0) break;
            buf[n] = 0;
            out.append(buf, n);
            auto header_end = out.find("\r\n\r\n");
            if (header_end == std::string::npos) continue;

            int content_length = 0;
            std::string header = out.substr(0, header_end);
            std::transform(header.begin(), header.end(), header.begin(), ::tolower);
            auto p = header.find("content-length:");
            if (p != std::string::npos) {
                try { content_length = std::stoi(header.substr(p + 15)); }
                catch (...) { content_length = 0; }
            }
            if (static_cast<int>(out.size() - (header_end + 4)) >= content_length) break;
        }
        return out;
    }
};

class EndfieldApp {
public:
    EndfieldApp(int argc, char* argv[]) {
        exe_dir = Platform::executable_dir(argv[0]);
        // If the executable is inside dist/, use the project root so web/ and levels/ can be found.
        if (!std::filesystem::exists(exe_dir + "/web") &&
            std::filesystem::exists(std::filesystem::path(exe_dir).parent_path() / "web")) {
            exe_dir = std::filesystem::path(exe_dir).parent_path().string();
        }
        port = 8080;
        if (argc > 1) {
            try { port = std::stoi(argv[1]); }
            catch (...) { port = 8080; }
        }
    }

    int run() {
        Platform::setup_console();
        if (!Platform::setup_network()) {
            std::cerr << "[Error] Failed to initialize network.\n";
            return 1;
        }

        RequestRouter router(exe_dir, game_state, 0);
        WebServer server(port, router);
        if (!server.start()) {
            std::cerr << "[Error] Port " << port << " already in use. Try another port, e.g. 8081.\n";
            Platform::cleanup_network();
            return 1;
        }

        print_banner();
        std::thread([this]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(600));
            Platform::open_browser(port);
        }).detach();

        server.run_forever();
        Platform::cleanup_network();
        return 0;
    }

private:
    int port;
    std::string exe_dir;
    GameState game_state;

    void print_banner() const {
        std::cout << "================================================\n"
                  << "  Arknights Endfield - Circuit Repair Dashboard\n"
                  << "  Object-Oriented C++ Launcher + Web UI\n"
                  << "  http://localhost:" << port << "\n"
                  << "  Ctrl+C to quit\n"
                  << "================================================\n";
        std::cout.flush();
    }
};

int main(int argc, char* argv[]) {
    EndfieldApp app(argc, argv);
    return app.run();
}
