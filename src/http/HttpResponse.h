#pragma once
#include "../GameState.h"
#include <sstream>
#include <string>

/**
 * HttpResponse
 *
 * 負責把資料包成 HTTP 回應格式。
 * ApiController 和 StaticFileService 只需要建立 HttpResponse，
 * 不需要知道底層 socket 怎麼送資料。
 */
class HttpResponse {
public:
    int status = 200;
    std::string contentType = "text/plain; charset=utf-8";
    std::string body;

    static HttpResponse ok(const std::string& body,
                           const std::string& contentType = "application/json; charset=utf-8") {
        return {200, contentType, body};
    }

    static HttpResponse error(int status, const std::string& message) {
        return {status, "application/json; charset=utf-8", "{\"error\":" + jstr(message) + "}"};
    }

    std::string serialize() const {
        std::ostringstream output;

        output << "HTTP/1.1 " << status << " " << reasonPhrase(status) << "\r\n"
               << "Content-Type: " << contentType << "\r\n"
               << "Content-Length: " << body.size() << "\r\n"
               << "Access-Control-Allow-Origin: *\r\n"
               << "Connection: close\r\n\r\n"
               << body;

        return output.str();
    }

private:
    static std::string reasonPhrase(int status) {
        if (status == 200) return "OK";
        if (status == 400) return "Bad Request";
        if (status == 403) return "Forbidden";
        if (status == 404) return "Not Found";
        return "OK";
    }
};
