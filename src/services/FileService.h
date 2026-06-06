#pragma once
#include "../http/HttpRequest.h"
#include "../http/HttpResponse.h"
#include <fstream>
#include <iterator>
#include <string>

/**
 * FileService
 *
 * 專門處理網頁靜態檔案：
 * 1. 讀取 web/index.html、css、js、音樂、圖片
 * 2. 判斷 Content-Type
 * 3. 避免 "../" 路徑穿越
 */
class FileService {
public:
    explicit FileService(std::string webRoot)
        : webRoot_(std::move(webRoot)) {}

    HttpResponse serve(const HttpRequest& request) const {
        std::string localPath = request.path;

        if (localPath == "/" || localPath.empty()) {
            localPath = "/index.html";
        }

        if (looksUnsafe(localPath)) {
            return HttpResponse::error(403, "Forbidden");
        }

        std::string fullPath = webRoot_ + localPath;
        for (char& ch : fullPath) {
            if (ch == '\\') ch = '/';
        }

        std::string content = readAll(fullPath);
        if (content.empty()) {
            return {404, "text/plain; charset=utf-8", "Not Found: " + fullPath};
        }

        return HttpResponse::ok(content, contentType(fullPath));
    }

private:
    std::string webRoot_;

    static std::string readAll(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) return "";

        return std::string(
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()
        );
    }

    static bool endsWith(const std::string& text, const std::string& suffix) {
        return text.size() >= suffix.size()
            && text.substr(text.size() - suffix.size()) == suffix;
    }

    static std::string contentType(const std::string& path) {
        if (endsWith(path, ".html")) return "text/html; charset=utf-8";
        if (endsWith(path, ".css"))  return "text/css; charset=utf-8";
        if (endsWith(path, ".js"))   return "application/javascript; charset=utf-8";
        if (endsWith(path, ".json")) return "application/json; charset=utf-8";
        if (endsWith(path, ".png"))  return "image/png";
        if (endsWith(path, ".jpg") || endsWith(path, ".jpeg")) return "image/jpeg";
        if (endsWith(path, ".svg"))  return "image/svg+xml";
        if (endsWith(path, ".ico"))  return "image/x-icon";
        if (endsWith(path, ".wav"))  return "audio/wav";
        if (endsWith(path, ".mp3"))  return "audio/mpeg";
        return "text/plain; charset=utf-8";
    }

    static bool looksUnsafe(const std::string& path) {
        return path.find("..") != std::string::npos;
    }
};
