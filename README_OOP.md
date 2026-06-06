# OOP 架構說明

這一版把主要新增功能整理成物件導向架構，放在 `web/js/` 資料夾中。

## 資料夾結構

```text
web/js/
├─ core/
│  ├─ GameApp.js
│  └─ EventBinder.js
├─ managers/
│  ├─ AudioManager.js
│  └─ ModalManager.js
├─ features/
│  ├─ AuthManager.js
│  └─ FormalGameManager.js
└─ data/
   └─ FormalLevelRepository.js
```

## Class 職責

| Class | 功能 |
|---|---|
| GameApp | 主程式入口，負責建立並初始化各功能物件 |
| EventBinder | 統一處理按鈕與事件綁定，避免重複綁定 |
| AudioManager | 管理背景音樂，例如回 Dashboard 時只保留 Dashboard BGM |
| ModalManager | 管理登入、登出、匯入設定檔等彈窗 |
| AuthManager | 管理登入狀態、使用者按鈕、登出流程 |
| FormalLevelRepository | 管理正式遊戲的關卡資料與驗證解答 |
| FormalGameManager | 管理正式遊戲地圖、關卡載入、自動解題、通關判斷與進度 |

## OOP 說明

主程式不再把所有功能都寫在同一段流程裡，而是依照功能拆成不同物件。

例如：

```js
const app = new GameApp();
app.init();
```

`GameApp` 會建立：

```js
this.audioManager = new AudioManager();
this.modalManager = new ModalManager();
this.authManager = new AuthManager(...);
this.formalGameManager = new FormalGameManager(...);
```

這樣可以清楚說明：

1. 每個 class 有自己的責任。
2. 修改音樂時只需要看 `AudioManager`。
3. 修改登入登出時只需要看 `AuthManager`。
4. 修改正式遊戲時只需要看 `FormalGameManager`。
5. 關卡資料統一由 `FormalLevelRepository` 提供。

## 正式關卡驗證

正式遊戲仍保留前一版的 10 個 txt 關卡與驗證解答，驗證報告在：

```text
web/levels/formal/verification_report.json
```
