# C++ 物件導向架構說明

老師主要看 C++ 的話，建議從這幾個檔案看：

```text
main.cpp
src/app/EndfieldApp.h
src/services/WebServer.h
src/services/RequestRouter.h
src/services/ApiController.h
src/services/FileService.h
src/GameState.h
src/Board.h
src/Part.h
src/Parser.h
src/Solver.h
```

## 一、主程式入口

```cpp
#include "src/app/EndfieldApp.h"

int main(int argc, char** argv) {
    EndfieldApp app(argc, argv);
    return app.run();
}
```

這樣 main.cpp 很乾淨，只負責建立主程式物件，符合 OOP 的設計方式。

## 二、各 class 分工

| Class | 檔案 | 負責功能 |
|---|---|---|
| EndfieldApp | src/app/EndfieldApp.h | 程式入口，組合 GameState、Router、Server |
| Platform | src/platform/Platform.h | OS 相關功能，例如開瀏覽器、WinSock 初始化 |
| WebServer | src/services/WebServer.h | Socket server，接收瀏覽器 request |
| RequestRouter | src/services/RequestRouter.h | 判斷 request 要走 API 還是靜態檔案 |
| ApiController | src/services/ApiController.h | 處理 `/api/place`、`/api/solve` 等遊戲 API |
| FileService | src/services/FileService.h | 讀取 `web/index.html`、JS、圖片、音樂 |
| HttpRequest | src/http/HttpRequest.h | 解析 HTTP request |
| HttpResponse | src/http/HttpResponse.h | 產生 HTTP response |
| FormData | src/http/FormData.h | 解析 POST 表單資料 |
| GameState | src/GameState.h | 管理目前關卡、盤面、零件與玩家操作 |
| Board | src/Board.h | 盤面規則、放置檢查、勝利判斷 |
| Part | src/Part.h | 零件形狀、旋轉、位置 |
| Parser | src/Parser.h | 解析 txt 關卡設定檔 |
| Solver | src/Solver.h | 自動解題，使用回溯與剪枝 |

## 三、OOP 設計概念

### 1. 封裝 Encapsulation

每個 class 只管理自己的資料與行為。

例如 `Board` 只負責盤面：

```cpp
bool can_place(const Part& p, int r0, int c0) const;
bool place(Part& p, int r0, int c0);
void remove(Part& p);
bool check_win() const;
```

`Solver` 只負責解題：

```cpp
bool solve();
std::vector<SolutionCell> get_solution_cells() const;
```

### 2. 單一職責 Single Responsibility

原本如果把 HTTP、遊戲邏輯、檔案讀取都放在 main.cpp 會很難維護。

現在拆成：

```text
WebServer        只管連線
RequestRouter    只管路由
ApiController    只管 API
GameState        只管遊戲狀態
Board            只管盤面規則
Solver           只管自動解題
```

### 3. 物件組合 Composition

`EndfieldApp` 把各功能物件組合起來：

```cpp
GameState gameState;
RequestRouter router(applicationRoot, gameState);
WebServer server(port_, router);
```

這代表程式不是用一大堆全域函式，而是由物件合作完成。

## 四、老師看程式時可以怎麼說

可以這樣說明：

> 我的 C++ 主程式使用物件導向方式設計，main.cpp 只建立 EndfieldApp 物件。
> 遊戲邏輯、盤面、零件、關卡解析、自動解題、API server 都拆成不同 class。
> 例如 Board 負責盤面與勝利判定，Part 負責零件形狀與旋轉，Solver 負責自動解題，GameState 負責管理目前遊戲狀態。
> WebServer、RequestRouter 和 ApiController 則負責讓前端網頁可以透過 API 操作遊戲。

## 五、原本主程式備份

原本較集中的 main.cpp 已備份為：

```text
main_legacy_before_oop_refactor.cpp
```

目前真正編譯使用的是新的：

```text
main.cpp
```


## 前端補充 class

雖然老師主要看 C++，但前端也補了一個 OOP class：

```text
web/js/features/GuestAndPresetFixManager.js
```

負責：

1. Guest 每次重新開啟網頁都是全新進度。
2. 預設遊戲與自訂關卡的自動解題按鈕不被正式遊戲邏輯覆蓋。
