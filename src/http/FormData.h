#pragma once
#include <map>
#include <sstream>
#include <string>

/**
 * UrlCodec
 *
 * 處理 application/x-www-form-urlencoded 的 URL decode。
 */
class UrlCodec {
public:
    static std::string decode(const std::string& text) {
        std::string output;

        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '%' && i + 2 < text.size()) {
                output += static_cast<char>(hex(text[i + 1]) * 16 + hex(text[i + 2]));
                i += 2;
            } else if (text[i] == '+') {
                output += ' ';
            } else {
                output += text[i];
            }
        }

        return output;
    }

private:
    static int hex(char ch) {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
        return 0;
    }
};

/**
 * FormData
 *
 * 將 POST body 轉成 key-value map。
 */
class FormData {
public:
    static std::map<std::string, std::string> parse(const std::string& body) {
        std::map<std::string, std::string> data;
        std::istringstream stream(body);
        std::string item;

        while (std::getline(stream, item, '&')) {
            const auto equalPosition = item.find('=');
            if (equalPosition == std::string::npos) continue;

            const std::string key = UrlCodec::decode(item.substr(0, equalPosition));
            const std::string value = UrlCodec::decode(item.substr(equalPosition + 1));
            data[key] = value;
        }

        return data;
    }
};
