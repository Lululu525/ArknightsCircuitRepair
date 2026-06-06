#pragma once
#include "../GameState.h"
#include "../http/FormData.h"
#include "../http/HttpRequest.h"
#include "../http/HttpResponse.h"
#include <functional>
#include <map>
#include <string>

/**
 * ApiController
 *
 * 負責處理所有 /api 開頭的路由。
 *
 * 這個 class 只做「路由對應」：
 * 1. /api/load       → 載入關卡
 * 2. /api/place      → 放置零件
 * 3. /api/rotate     → 旋轉零件
 * 4. /api/solve      → 啟動自動解題
 * 5. /api/state      → 回傳目前狀態
 *
 * 真正的遊戲規則都放在 GameState / Board / Solver。
 */
class ApiController {
public:
    ApiController(GameState& gameState, std::string applicationRoot)
        : gameState_(gameState),
          applicationRoot_(std::move(applicationRoot)) {}

    HttpResponse handle(const HttpRequest& request) {
        try {
            if (request.path == "/api/levels" && request.method == "GET") {
                return json("{\"levels\":" + levels_json(applicationRoot_ + "/levels") + "}");
            }

            if (request.path == "/api/load" && request.method == "POST") {
                auto form = FormData::parse(request.body);
                if (!form.count("path") || form["path"].empty()) {
                    return HttpResponse::error(400, "no path");
                }

                gameState_.load(form["path"]);
                return json(gameState_.to_json());
            }

            if (request.path == "/api/load_custom" && request.method == "POST") {
                gameState_.load_string(request.body, "custom");
                return json(gameState_.to_json());
            }

            if (request.path == "/api/state" && request.method == "GET") {
                return requireGame([&] {
                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/place" && request.method == "POST") {
                return requireGame([&] {
                    auto form = FormData::parse(request.body);
                    const int pid = toInt(form, "pid");
                    const int row = toInt(form, "row");
                    const int col = toInt(form, "col");

                    if (!gameState_.try_place(pid, row, col)) {
                        gameState_.message = "Cannot place: cell occupied or out of bounds";
                    }

                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/remove" && request.method == "POST") {
                return requireGame([&] {
                    auto form = FormData::parse(request.body);
                    gameState_.try_remove(toInt(form, "pid"));
                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/rotate" && request.method == "POST") {
                return requireGame([&] {
                    auto form = FormData::parse(request.body);
                    gameState_.try_rotate(toInt(form, "pid"));
                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/move" && request.method == "POST") {
                return requireGame([&] {
                    auto form = FormData::parse(request.body);
                    gameState_.try_move(toInt(form, "pid"), toInt(form, "dr"), toInt(form, "dc"));
                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/reset" && request.method == "POST") {
                return requireGame([&] {
                    gameState_.reset();
                    return json(gameState_.to_json());
                });
            }

            if (request.path == "/api/solve" && request.method == "POST") {
                return requireGame([&] {
                    gameState_.start_solver();
                    return json("{\"status\":\"started\"}");
                });
            }

            return HttpResponse::error(404, "not found");
        } catch (std::exception& error) {
            return HttpResponse::error(400, error.what());
        }
    }

private:
    GameState& gameState_;
    std::string applicationRoot_;

    static HttpResponse json(const std::string& body) {
        return HttpResponse::ok(body, "application/json; charset=utf-8");
    }

    static int toInt(const std::map<std::string, std::string>& form,
                     const std::string& key) {
        const auto it = form.find(key);
        if (it == form.end()) return 0;

        try {
            return std::stoi(it->second);
        } catch (...) {
            return 0;
        }
    }

    template<typename Action>
    HttpResponse requireGame(Action action) {
        if (!gameState_.board) {
            return HttpResponse::error(400, "no game");
        }

        return action();
    }
};
