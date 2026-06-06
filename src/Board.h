/**
 * Board.h — 盤面類別 (Board Class)
 *
 * 【遊戲規則 - 盤面】
 *  盤面是一個 M×N 的格子。
 *  每個格子有四種狀態：
 *    EMPTY   (CT_EMPTY)   — 可放置零件
 *    BLOCKED (CT_BLOCKED) — 禁止放置（不可動的障礙格）
 *    FIXED   (CT_FIXED)   — 預先固定的零件（視同已佔格，但不可移動）
 *    PLACED  (part_id≥0)  — 玩家放置的零件佔格
 *
 * 【勝利條件】
 *  對每種顏色 ci（0 到 num_colors-1）：
 *    每一列 r：該列中 color=ci 的格子數 == row_req[ci][r]
 *    每一欄 c：該欄中 color=ci 的格子數 == col_req[ci][c]
 *  所有顏色的列/欄需求都滿足才算過關。
 *
 * 【放置規則】
 *  零件不可超出盤面範圍。
 *  零件不可放在 BLOCKED 格或已有其他零件/FIXED 格的位置。
 *  零件可以彼此不相連（不同於傳統 Nonogram 需要連續）。
 */
#pragma once
#include "Part.h"
#include <vector>
#include <utility>
#include <string>
#include <stdexcept>

// ──────────────────────────────────────────────────
// 格子型別常數
// ──────────────────────────────────────────────────
enum CellType {
    CT_EMPTY   = -1,  // 空格，可放置
    CT_BLOCKED = -2,  // 禁止格，無法放置任何零件
    CT_FIXED   = -3   // 固定零件格，預先佔據，不可移動
};

// 單一格子
struct Cell {
    int type      = CT_EMPTY;  // CT_EMPTY / CT_BLOCKED / CT_FIXED / part_id(≥0)
    int color_idx = -1;        // 格子的顏色索引（FIXED 或已放置零件）
};

// ──────────────────────────────────────────────────
// Board：代表一個關卡的盤面
// ──────────────────────────────────────────────────
class Board {
public:
    int num_colors;  // 顏色種數
    int rows;        // 盤面列數 M
    int cols;        // 盤面欄數 N

    // 每種顏色的列/欄需求
    // row_req[color][row]  — 第 row 列需要 color 顏色的格子數
    // col_req[color][col]  — 第 col 欄需要 color 顏色的格子數
    std::vector<std::vector<int>> row_req;
    std::vector<std::vector<int>> col_req;

    // 固定零件位置：fixed_cells[color] = list of (row, col)
    std::vector<std::vector<std::pair<int,int>>> fixed_cells;

    // 禁止格位置：blocked = list of (row, col)
    std::vector<std::pair<int,int>> blocked;

    // 格子狀態矩陣 grid[row][col]
    std::vector<std::vector<Cell>> grid;

    // ── 建構子 ──────────────────────────────────────
    Board(int C, int M, int N)
        : num_colors(C), rows(M), cols(N),
          row_req(C, std::vector<int>(M, 0)),
          col_req(C, std::vector<int>(N, 0)),
          fixed_cells(C),
          grid(M, std::vector<Cell>(N)) {}

    Board(const Board&) = default;
    Board& operator=(const Board&) = default;

    /**
     * setup() — 初始化格子狀態
     * 在載入關卡資料後呼叫，將 blocked 和 fixed_cells
     * 寫入 grid 矩陣。
     */
    void setup() {
        // 重置所有格子
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c) {
                grid[r][c].type      = CT_EMPTY;
                grid[r][c].color_idx = -1;
            }
        // 標記禁止格
        for (auto [r, c] : blocked)
            if (inb(r, c)) grid[r][c].type = CT_BLOCKED;
        // 標記固定零件格
        for (int ci = 0; ci < num_colors; ++ci)
            for (auto [r, c] : fixed_cells[ci])
                if (inb(r, c)) {
                    grid[r][c].type      = CT_FIXED;
                    grid[r][c].color_idx = ci;
                }
    }

    // ── 基本查詢 ────────────────────────────────────

    /** inb() — 座標是否在盤面範圍內 */
    bool inb(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    // ── 放置與移除 ──────────────────────────────────

    /**
     * can_place() — 檢查零件 p 能否放在 (r0, c0)
     *
     * 【規則】
     *  1. 零件所有佔格必須在盤面內
     *  2. 佔格不可是 BLOCKED、FIXED 或已有其他零件
     */
    bool can_place(const Part& p, int r0, int c0) const {
        for (auto [dr, dc] : p.cells()) {
            int r = r0 + dr, c = c0 + dc;
            if (!inb(r, c))                   return false;
            if (grid[r][c].type != CT_EMPTY)  return false;
        }
        return true;
    }

    /**
     * place() — 將零件 p 放在 (r0, c0)
     * 成功返回 true，失敗（無法放置）返回 false。
     * 放置成功後 p.on_board = true，p.row = r0，p.col = c0。
     */
    bool place(Part& p, int r0, int c0) {
        if (!can_place(p, r0, c0)) return false;
        for (auto [dr, dc] : p.cells()) {
            int r = r0 + dr, c = c0 + dc;
            grid[r][c].type      = p.part_id;
            grid[r][c].color_idx = p.color_idx;
        }
        p.row      = r0;
        p.col      = c0;
        p.on_board = true;
        return true;
    }

    /**
     * remove() — 從盤面移除零件 p
     * 只清除 grid 中屬於 p.part_id 的格子。
     * 移除後 p.on_board = false，p.row = p.col = -1。
     */
    void remove(Part& p) {
        if (!p.on_board) return;
        for (auto [dr, dc] : p.cells()) {
            int r = p.row + dr, c = p.col + dc;
            if (inb(r, c) && grid[r][c].type == p.part_id) {
                grid[r][c].type      = CT_EMPTY;
                grid[r][c].color_idx = -1;
            }
        }
        p.row      = -1;
        p.col      = -1;
        p.on_board = false;
    }

    // ── 計數查詢 ────────────────────────────────────

    /** 第 r 列中顏色 ci 的格子數（含 FIXED 格）*/
    int count_color_row(int r, int ci) const {
        int cnt = 0;
        for (int c = 0; c < cols; ++c)
            if (grid[r][c].color_idx == ci) ++cnt;
        return cnt;
    }

    /** 第 c 欄中顏色 ci 的格子數（含 FIXED 格）*/
    int count_color_col(int c, int ci) const {
        int cnt = 0;
        for (int r = 0; r < rows; ++r)
            if (grid[r][c].color_idx == ci) ++cnt;
        return cnt;
    }

    // ── 勝利判定 ────────────────────────────────────

    /**
     * check_win() — 檢查是否達成勝利條件
     *
     * 對所有顏色 ci，所有列 r 和欄 c：
     *   count_color_row(r, ci) == row_req[ci][r]
     *   count_color_col(c, ci) == col_req[ci][c]
     * 全部滿足才回傳 true。
     */
    bool check_win() const {
        for (int ci = 0; ci < num_colors; ++ci) {
            for (int r = 0; r < rows; ++r)
                if (count_color_row(r, ci) != row_req[ci][r]) return false;
            for (int c = 0; c < cols; ++c)
                if (count_color_col(c, ci) != col_req[ci][c]) return false;
        }
        return true;
    }

    // ── 狀態查詢（用於 UI 提示）───────────────────────

    /**
     * row_status() — 列的填充狀態
     * 返回：0 = 剛好符合，1 = 超出需求，-1 = 尚未達到
     */
    int row_status(int r, int ci) const {
        int cur = count_color_row(r, ci), req = row_req[ci][r];
        return cur == req ? 0 : (cur > req ? 1 : -1);
    }

    /**
     * col_status() — 欄的填充狀態
     * 返回：0 = 剛好符合，1 = 超出需求，-1 = 尚未達到
     */
    int col_status(int c, int ci) const {
        int cur = count_color_col(c, ci), req = col_req[ci][c];
        return cur == req ? 0 : (cur > req ? 1 : -1);
    }

    // ── 剪枝判斷（供自動解題使用）──────────────────────

    /**
     * can_still_win() — 快速剪枝：目前狀態是否可能達成勝利？
     * 只要任何列/欄的目前數量超過需求就回傳 false（提前放棄）。
     * 不超過但尚未達到則仍回傳 true（繼續搜尋）。
     */
    bool can_still_win() const {
        for (int ci = 0; ci < num_colors; ++ci) {
            for (int r = 0; r < rows; ++r)
                if (count_color_row(r, ci) > row_req[ci][r]) return false;
            for (int c = 0; c < cols; ++c)
                if (count_color_col(c, ci) > col_req[ci][c]) return false;
        }
        return true;
    }

    // ── 文字輸出（自動解題系統用）──────────────────────

    /**
     * print() — 以文字輸出盤面狀態（符合作業規格）
     *
     * 輸出格式：
     *   BLOCKED → "X"
     *   FIXED   → "="（不論顏色）
     *   EMPTY   → "_"
     *   PLACED  → 零件編號（整數）
     *   每格以空格分隔
     */
    void print() const {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (c) printf(" ");
                const Cell& cell = grid[r][c];
                if      (cell.type == CT_BLOCKED) printf("X");
                else if (cell.type == CT_FIXED)   printf("=");
                else if (cell.type == CT_EMPTY)   printf("_");
                else                              printf("%d", cell.type);
            }
            printf("\n");
        }
    }
};
