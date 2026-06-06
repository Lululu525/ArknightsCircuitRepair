/**
 * main.cpp
 *
 * C++ OOP 版本主程式。
 *
 * 老師主要看 C++ 程式時，可以先從這裡看：
 * main() 只負責建立 EndfieldApp，真正功能由各 class 分工完成。
 *
 * 主要 class：
 *  - EndfieldApp      : 程式入口與組裝
 *  - WebServer        : Socket server
 *  - RequestRouter    : 路由分派
 *  - ApiController    : /api 遊戲操作
 *  - FileService      : 靜態檔案服務
 *  - GameState        : 遊戲狀態
 *  - Board            : 盤面規則
 *  - Part             : 零件物件
 *  - Parser           : 關卡檔解析
 *  - Solver           : 自動解題
 */

#include "src/app/EndfieldApp.h"

int main(int argc, char** argv) {
    EndfieldApp app(argc, argv);
    return app.run();
}
