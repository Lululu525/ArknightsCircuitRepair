#pragma once
#include <algorithm>
#include <sstream>
#include <string>

/**
 * HttpRequest
 *
 * 將瀏覽器送來的原始 HTTP 字串解析成物件。
 * 主要包含：
 * 1. method: GET / POST
 * 2. path: /api/state、/index.html 等
 * 3. body: POST 表單內容或自訂關卡文字
 */
class HttpRequest {
public:
    std::string method;
    std::string path;
    std::string body;

    static HttpRequest parse(const std::string& raw) {
        HttpRequest request;

        std::istringstream stream(raw);
        std::string line;
        std::getline(stream, line);

        std::istringstream firstLine(line);
        std::string url;
        firstLine >> request.method >> url;

        const auto queryPosition = url.find('?');
        request.path = queryPosition == std::string::npos
            ? url
            : url.substr(0, queryPosition);

        int contentLength = 0;

        while (std::getline(stream, line) && line != "\r" && !line.empty()) {
            std::string lower = line;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

            if (lower.find("content-length:") == 0) {
                try {
                    contentLength = std::stoi(line.substr(line.find(':') + 1));
                } catch (...) {
                    contentLength = 0;
                }
            }
        }

        if (contentLength > 0) {
            request.body.resize(contentLength);
            stream.read(&request.body[0], contentLength);
            request.body = request.body.substr(0, static_cast<size_t>(stream.gcount()));
        }

        return request;
    }
};
