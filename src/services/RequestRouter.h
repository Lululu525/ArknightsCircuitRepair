#pragma once
#include "ApiController.h"
#include "FileService.h"

/**
 * RequestRouter
 *
 * 負責決定 HTTP request 要交給誰處理：
 * 1. /api/... → ApiController
 * 2. 其他路徑 → FileService
 */
class RequestRouter {
public:
    RequestRouter(std::string applicationRoot, GameState& gameState)
        : fileService_(applicationRoot + "/web"),
          apiController_(gameState, applicationRoot) {}

    HttpResponse route(const HttpRequest& request) {
        if (request.path.find("/api/") == 0) {
            return apiController_.handle(request);
        }

        return fileService_.serve(request);
    }

private:
    FileService fileService_;
    ApiController apiController_;
};
