/**
 * Parser.h — 關卡設定檔解析器
 *
 * 【設定檔格式（作業規格）】
 *
 *   C M N                     ← C 種顏色，盤面 M 列 N 欄
 *
 *   （以下區塊重複 C 次，每次對應一種顏色）
 *   row_req[0] ... row_req[M-1]   ← M 個數字：每列需要的格子數
 *   col_req[0] ... col_req[N-1]   ← N 個數字：每欄需要的格子數
 *   X1                            ← 該顏色不可動零件的數量
 *   row col                       ← X1 個座標（左上角為 0,0）
 *   ...
 *
 *   X2                            ← 不可放置格（blocked）的數量
 *   row col                       ← X2 個座標
 *   ...
 *
 *   （以下區塊重複直到 EOF，每次描述一個零件）
 *   ColorIndex M2 N2              ← 零件顏色索引，大小 M2×N2
 *   01 陣列 (M2 行，每行 N2 個數字)  ← 1=佔格，0=空格
 *   ...
 */
#pragma once
#include "Board.h"
#include "Part.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <string>

// 解析結果：包含盤面和零件列表
struct GameData {
    Board           board;
    std::vector<Part> parts;

    GameData(int C, int M, int N) : board(C, M, N) {}
};

// ──────────────────────────────────────────────────
// 內部共用解析邏輯
// ──────────────────────────────────────────────────
namespace detail {

inline GameData parse_tokens(const std::vector<int>& tok) {
    if (tok.empty()) throw std::runtime_error("Empty input");

    int idx = 0;
    auto next = [&]() -> int {
        if (idx >= (int)tok.size())
            throw std::runtime_error("Unexpected end of data");
        return tok[idx++];
    };

    // ── 標頭：顏色數、列數、欄數 ──
    int C = next(), M = next(), N = next();
    if (C < 1 || M < 1 || N < 1)
        throw std::runtime_error("Invalid board dimensions");

    GameData gd(C, M, N);
    Board& board = gd.board;

    // ── 每種顏色的需求與固定格 ──
    for (int ci = 0; ci < C; ++ci) {
        // M 個列需求
        for (int r = 0; r < M; ++r)
            board.row_req[ci][r] = next();
        // N 個欄需求
        for (int c = 0; c < N; ++c)
            board.col_req[ci][c] = next();
        // X1 個固定格座標
        int X1 = next();
        for (int i = 0; i < X1; ++i) {
            int r = next(), c = next();
            board.fixed_cells[ci].push_back({r, c});
        }
    }

    // ── X2 個禁止格座標 ──
    int X2 = next();
    for (int i = 0; i < X2; ++i) {
        int r = next(), c = next();
        board.blocked.push_back({r, c});
    }

    // ── 初始化格子狀態 ──
    board.setup();

    // ── 零件列表（直到資料結束）──
    int pid = 0;
    while (idx < (int)tok.size()) {
        int ci = next(), M2 = next(), N2 = next();
        if (M2 < 1 || N2 < 1) throw std::runtime_error("Invalid part size");
        std::vector<std::vector<int>> shape(M2, std::vector<int>(N2));
        for (int r = 0; r < M2; ++r)
            for (int c = 0; c < N2; ++c)
                shape[r][c] = next();
        gd.parts.emplace_back(pid++, ci, shape);
    }

    return gd;
}

} // namespace detail

// ──────────────────────────────────────────────────
// 公開介面
// ──────────────────────────────────────────────────

/**
 * parse_game_file() — 從檔案路徑解析關卡
 * @param path  .txt 設定檔的路徑
 * @throws std::runtime_error 若檔案無法開啟或格式錯誤
 */
inline GameData parse_game_file(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open file: " + path);

    std::vector<int> tok;
    int x;
    while (f >> x) tok.push_back(x);

    return detail::parse_tokens(tok);
}

/**
 * parse_game_string() — 從字串內容解析關卡
 * @param content  設定檔的文字內容
 * @param name     關卡名稱（供顯示用）
 * @throws std::runtime_error 若格式錯誤
 */
inline GameData parse_game_string(const std::string& content,
                                   const std::string& /*name*/ = "custom") {
    std::istringstream iss(content);
    std::vector<int> tok;
    int x;
    while (iss >> x) tok.push_back(x);

    return detail::parse_tokens(tok);
}
