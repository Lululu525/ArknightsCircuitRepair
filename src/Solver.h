/**
 * Solver.h — 自動解題引擎
 *
 * 【演算法說明】
 *  使用帶剪枝的回溯搜尋（Backtracking with Pruning）。
 *
 *  搜尋策略：
 *    1. 零件排序：優先放置格子數多的大零件（縮小搜尋空間）
 *    2. 旋轉去重：對每個零件列舉最多 4 種不重複旋轉
 *    3. 剪枝條件：放置後若任何列/欄的已填數超過需求，立即回溯
 *    4. 超時保護：設定時限，避免複雜關卡卡死
 *
 * 【時間複雜度】
 *  最壞 O(4^n × M×N) 但剪枝大幅降低實際搜尋量。
 *  典型 6~8 個零件的關卡在 1 秒內可解。
 */
#pragma once
#include "Board.h"
#include "Part.h"
#include <vector>
#include <set>
#include <string>
#include <algorithm>
#include <chrono>

// ──────────────────────────────────────────────────
// Solver：解題引擎
// ──────────────────────────────────────────────────
class Solver {
public:
    Board             board;     // 解題用的盤面副本（與原關卡獨立）
    std::vector<Part> parts;     // 解題用的零件副本
    bool              solved    = false;   // 是否找到解答
    bool              timed_out = false;   // 是否超時

    // 解題截止時間
    std::chrono::steady_clock::time_point deadline;

    // ── 建構子 ──────────────────────────────────────
    /**
     * @param b            盤面（副本，會被修改）
     * @param ps           零件列表（副本）
     * @param timeout_sec  最大解題時間（秒），預設 15 秒
     */
    Solver(const Board& b, const std::vector<Part>& ps,
           double timeout_sec = 15.0)
        : board(b), parts(ps) {
        deadline = std::chrono::steady_clock::now()
                 + std::chrono::milliseconds((long long)(timeout_sec * 1000));

        // 收集可移動零件（排除固定格），按格子數降序排列
        for (auto& p : parts)
            if (!p.fixed) movable_.push_back(&p);

        std::sort(movable_.begin(), movable_.end(),
            [](const Part* a, const Part* b) {
                return a->cell_count() > b->cell_count();
            });
    }

    /**
     * solve() — 執行解題，返回是否成功
     * 解題成功後，board 的狀態即為解答。
     * parts 中各零件的 row/col 也記錄了放置位置。
     */
    bool solve() {
        solved = backtrack(0);
        return solved;
    }

    /**
     * get_solution_cells() — 回傳解答的格子位置（用於 hint 顯示）
     * 返回 {row, col, color_idx} 的列表。
     */
    struct SolutionCell { int row, col, color; };
    std::vector<SolutionCell> get_solution_cells() const {
        std::vector<SolutionCell> result;
        for (int r = 0; r < board.rows; ++r)
            for (int c = 0; c < board.cols; ++c) {
                const Cell& cell = board.grid[r][c];
                if (cell.type >= 0) // placed piece
                    result.push_back({r, c, cell.color_idx});
            }
        return result;
    }

private:
    std::vector<Part*> movable_;  // 待放置零件指標（按大小排序）

    // ── 核心回溯函數 ────────────────────────────────
    /**
     * backtrack(idx) — 遞迴放置第 idx 個零件
     *
     * 終止條件：
     *   idx == movable_.size() → 所有零件已放置，檢查勝利條件
     *
     * 剪枝條件：
     *   board.can_still_win() 為 false → 提前放棄此分支
     *
     * 超時條件：
     *   超過 deadline → 設 timed_out=true，回傳 false
     */
    bool backtrack(int idx) {
        // 超時檢查
        if (std::chrono::steady_clock::now() > deadline) {
            timed_out = true;
            return false;
        }

        // 所有零件已放置 → 驗證勝利條件
        if (idx == (int)movable_.size())
            return board.check_win();

        Part* p = movable_[idx];
        auto original_shape = p->shape;

        // 嘗試 4 種旋轉（去重）
        std::set<std::string> tried_keys;
        for (int rot = 0; rot < 4; ++rot) {
            std::string key = p->shape_key();
            if (tried_keys.count(key) == 0) {
                tried_keys.insert(key);

                // 嘗試盤面上每個位置
                for (int r = 0; r < board.rows; ++r) {
                    for (int c = 0; c < board.cols; ++c) {
                        if (board.can_place(*p, r, c)) {
                            board.place(*p, r, c);

                            // 剪枝：若已超過需求，直接回溯
                            if (board.can_still_win()) {
                                if (backtrack(idx + 1)) return true;
                            }

                            board.remove(*p);

                            // 超時則立即終止
                            if (timed_out) {
                                p->shape = original_shape;
                                return false;
                            }
                        }
                    }
                }
            }
            p->rotate_cw();
        }

        // 恢復原始形狀（避免旋轉累積）
        p->shape = original_shape;
        return false;
    }
};
