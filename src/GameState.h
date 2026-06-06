/**
 * GameState.h — 遊戲狀態管理器
 *
 * 負責：
 *  1. 持有目前盤面（Board）與零件列表（Parts）
 *  2. 提供玩家操作介面（放置、移除、旋轉、移動）
 *  3. 追蹤閒置時間（30 秒後解鎖提示）
 *  4. 背景執行自動解題（Solver）
 *  5. 將遊戲狀態序列化為 JSON，供 HTTP API 回傳
 */
#pragma once
#include "Board.h"
#include "Part.h"
#include "Parser.h"
#include "Solver.h"
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <memory>

// ──────────────────────────────────────────────────
// JSON 輔助函數（內部使用）
// ──────────────────────────────────────────────────
static std::string jstr(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if      (c == '"')  out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else                out += c;
    }
    return out + "\"";
}
static std::string jint(int v)   { return std::to_string(v); }
static std::string jbool(bool v) { return v ? "true" : "false"; }

// ──────────────────────────────────────────────────
// 列出 levels 目錄的關卡檔案（JSON 陣列）
// ──────────────────────────────────────────────────
inline std::string levels_json(const std::string& levels_dir) {
    std::ostringstream o;
    o << "[";
    bool first = true;
    try {
        std::vector<std::string> files;
        for (auto& e : std::filesystem::directory_iterator(levels_dir))
            if (e.path().extension() == ".txt")
                files.push_back(e.path().string());
        std::sort(files.begin(), files.end());
        for (auto& f : files) {
            if (!first) o << ",";
            o << jstr(f);
            first = false;
        }
    } catch (...) {}
    o << "]";
    return o.str();
}

// ──────────────────────────────────────────────────
// GameState：遊戲狀態管理
// ──────────────────────────────────────────────────
struct GameState {
    // ── 核心資料 ──────────────────────────────────
    std::unique_ptr<Board> board;         // 目前盤面
    std::vector<Part>      parts;         // 目前零件狀態
    std::vector<Part>      initial_parts; // 關卡初始零件（用於重置）
    Board                  initial_board_state{1, 1, 1}; // 初始盤面
    std::string            filepath;      // 目前關卡路徑/名稱
    bool                   won = false;   // 是否已過關
    std::string            message;       // 最新狀態訊息
    std::string            message_type;  // "ok" / "err" / "info"

    // ── 閒置計時（提示解鎖）──────────────────────
    std::chrono::steady_clock::time_point last_action;

    // ── 自動解題（背景執行緒）────────────────────
    std::atomic<bool> solver_running{false};
    std::atomic<bool> solver_done{false};
    std::atomic<bool> solver_found{false};
    std::mutex        solver_mutex;
    Board*            solution_board = nullptr; // 解答盤面副本

    // ── 建構 / 解構 ─────────────────────────────
    GameState() { last_action = std::chrono::steady_clock::now(); }
    GameState(const GameState&) = delete;
    GameState& operator=(const GameState&) = delete;
    ~GameState() { delete solution_board; }

    // ── 閒置時間 ────────────────────────────────
    /** touch() — 記錄玩家有動作，重置閒置計時 */
    void touch() { last_action = std::chrono::steady_clock::now(); }

    /** idle_seconds() — 距上次操作的秒數 */
    double idle_seconds() const {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now() - last_action).count();
    }

    /** hint_unlocked() — 是否已閒置 ≥ 30 秒（可顯示提示）*/
    bool hint_unlocked() const { return idle_seconds() >= 30.0; }

    // ── 關卡載入 ────────────────────────────────

    /** load() — 從檔案路徑載入關卡 */
    void load(const std::string& path) {
        auto gd = parse_game_file(path);
        _init_from(gd, path);
    }

    /** load_string() — 從字串內容載入關卡 */
    void load_string(const std::string& content,
                     const std::string& name = "custom") {
        auto gd = parse_game_string(content, name);
        _init_from(gd, name);
    }

    // ── 玩家操作 ────────────────────────────────

    /**
     * reset() — 重置盤面到初始狀態
     * 移除所有玩家放置的零件，恢復零件形狀，不影響 FIXED 格。
     */
    void reset() {
        for (auto& p : parts)
            if (!p.fixed && p.on_board) board->remove(p);
        for (int i = 0; i < (int)parts.size(); ++i) {
            if (!parts[i].fixed) {
                parts[i].shape    = initial_parts[i].shape;
                parts[i].row      = -1;
                parts[i].col      = -1;
                parts[i].on_board = false;
            }
        }
        won          = false;
        message      = "Board reset";
        message_type = "info";
        touch();
    }

    /**
     * try_place() — 嘗試將零件 pid 放到 (row, col)
     *
     * 【規則】
     *  - 只能放置非固定、可移動的零件
     *  - 若零件已在盤面，先自動取下再重新放置
     *  - 放置成功後檢查勝利條件
     *
     * @return true 放置成功
     */
    bool try_place(int pid, int row, int col) {
        Part* p = find_part(pid);
        if (!p || p->fixed) return false;
        if (p->on_board) board->remove(*p);
        if (board->place(*p, row, col)) {
            won = board->check_win();
            if (won) { message = "MISSION COMPLETE!"; message_type = "ok"; }
            touch();
            return true;
        }
        message      = "Cannot place: cell occupied or out of bounds";
        message_type = "err";
        return false;
    }

    /**
     * try_remove() — 從盤面取下零件 pid
     * @return true 成功取下
     */
    bool try_remove(int pid) {
        Part* p = find_part(pid);
        if (!p || p->fixed || !p->on_board) return false;
        board->remove(*p);
        touch();
        return true;
    }

    /**
     * try_rotate() — 旋轉零件 pid（順時針 90°）
     *
     * 【規則】
     *  - 若零件在盤面上，旋轉後嘗試放回同一位置
     *  - 若同一位置無法放置，嘗試附近位置（±2 格）
     *  - 若都無法放置，零件從盤面取下（懸空）
     *  - 旋轉中心為零件實際佔格的幾何中心（trim 後）
     *
     * @return true 旋轉成功
     */
    bool try_rotate(int pid) {
        Part* p = find_part(pid);
        if (!p || p->fixed) return false;

        bool was_on = p->on_board;
        int  sr = p->row, sc = p->col;

        if (was_on) board->remove(*p);
        p->rotate_cw();

        if (was_on) {
            // 嘗試放回原位置
            if (!board->place(*p, sr, sc)) {
                // 嘗試附近位置（旋轉後形狀可能位移）
                bool placed = false;
                for (int dr = -2; dr <= 2 && !placed; ++dr)
                    for (int dc = -2; dc <= 2 && !placed; ++dc)
                        if (board->can_place(*p, sr+dr, sc+dc)) {
                            board->place(*p, sr+dr, sc+dc);
                            placed = true;
                        }
                if (!placed) {
                    p->row      = -1;
                    p->col      = -1;
                    p->on_board = false;
                }
            }
        }
        touch();
        return true;
    }

    /**
     * try_move() — 移動盤面上的零件 pid（WASD）
     *
     * 【規則】
     *  - 只能移動已在盤面上的非固定零件
     *  - 移動 (dr, dc) 個格子
     *  - 新位置若無法放置則移動失敗（不動）
     *  - 移動後檢查勝利條件
     *
     * @param dr  列位移（負=上，正=下）
     * @param dc  欄位移（負=左，正=右）
     * @return true 移動成功
     */
    bool try_move(int pid, int dr, int dc) {
        Part* p = find_part(pid);
        if (!p || p->fixed || !p->on_board) return false;

        int nr = p->row + dr, nc = p->col + dc;
        board->remove(*p);

        if (board->can_place(*p, nr, nc)) {
            board->place(*p, nr, nc);
            won = board->check_win();
            if (won) { message = "MISSION COMPLETE!"; message_type = "ok"; }
            touch();
            return true;
        }
        // 移動失敗，放回原位
        board->place(*p, p->row == -1 ? nr-dr : p->row,
                         p->col == -1 ? nc-dc : p->col);
        return false;
    }

    // ── 自動解題 ─────────────────────────────────

    /**
     * start_solver() — 在背景執行緒啟動自動解題
     * 解題完成後設定 solver_done / solver_found。
     * 若已在解題中則忽略。
     */
    void start_solver() {
        if (solver_running) return;
        solver_running = true;
        solver_done    = false;
        solver_found   = false;

        // 使用初始盤面的副本，避免影響玩家目前進度
        Board            snap       = initial_board_state;
        snap.setup();
        std::vector<Part> snap_parts = initial_parts;

        std::thread([this, snap, snap_parts]() mutable {
            Solver sv(snap, snap_parts, 15.0);
            bool   ok = sv.solve();

            std::lock_guard<std::mutex> lk(solver_mutex);
            solver_found = ok;
            if (ok) {
                delete solution_board;
                solution_board = new Board(sv.board);
            }
            solver_done    = true;
            solver_running = false;
        }).detach();
    }

    // ── JSON 序列化（供 HTTP API 使用）────────────

    /**
     * to_json() — 將完整遊戲狀態序列化為 JSON 字串
     * 包含：盤面大小、格子狀態、需求值、目前計數、
     *        零件列表、提示格子、解題狀態
     */
    std::string to_json() const {
        if (!board) return "{\"error\":\"no game loaded\"}";

        std::ostringstream o;
        o << "{\n";
        o << "\"rows\":"       << board->rows       << ",\n";
        o << "\"cols\":"       << board->cols       << ",\n";
        o << "\"num_colors\":" << board->num_colors << ",\n";
        o << "\"won\":"        << jbool(won)        << ",\n";
        o << "\"message\":"    << jstr(message)     << ",\n";
        o << "\"message_type\":" << jstr(message_type) << ",\n";
        o << "\"solver_running\":" << jbool((bool)solver_running) << ",\n";
        o << "\"solver_done\":"    << jbool((bool)solver_done)    << ",\n";
        o << "\"solver_found\":"   << jbool((bool)solver_found)   << ",\n";
        o << "\"filepath\":"       << jstr(filepath)              << ",\n";
        o << "\"idle_seconds\":"   << (int)idle_seconds()         << ",\n";
        o << "\"hint_unlocked\":"  << jbool(hint_unlocked())      << ",\n";

        // 格子狀態
        o << "\"grid\":[\n";
        for (int r = 0; r < board->rows; ++r) {
            o << "[";
            for (int c = 0; c < board->cols; ++c) {
                const Cell& cell = board->grid[r][c];
                o << "{\"type\":" << jint(cell.type)
                  << ",\"color\":" << jint(cell.color_idx) << "}";
                if (c + 1 < board->cols) o << ",";
            }
            o << "]";
            if (r + 1 < board->rows) o << ",";
            o << "\n";
        }
        o << "],\n";

        // 需求值
        _json_int2d(o, "row_req", board->row_req, board->num_colors);
        _json_int2d(o, "col_req", board->col_req, board->num_colors);

        // 目前填充數
        o << "\"row_cur\":[\n";
        for (int ci = 0; ci < board->num_colors; ++ci) {
            o << "[";
            for (int r = 0; r < board->rows; ++r) {
                o << board->count_color_row(r, ci);
                if (r + 1 < board->rows) o << ",";
            }
            o << "]";
            if (ci + 1 < board->num_colors) o << ",";
            o << "\n";
        }
        o << "],\n";

        o << "\"col_cur\":[\n";
        for (int ci = 0; ci < board->num_colors; ++ci) {
            o << "[";
            for (int c = 0; c < board->cols; ++c) {
                o << board->count_color_col(c, ci);
                if (c + 1 < board->cols) o << ",";
            }
            o << "]";
            if (ci + 1 < board->num_colors) o << ",";
            o << "\n";
        }
        o << "],\n";

        // 列/欄狀態（0=剛好, 1=超出, -1=不足）
        o << "\"row_status\":[\n";
        for (int ci = 0; ci < board->num_colors; ++ci) {
            o << "[";
            for (int r = 0; r < board->rows; ++r) {
                o << board->row_status(r, ci);
                if (r + 1 < board->rows) o << ",";
            }
            o << "]";
            if (ci + 1 < board->num_colors) o << ",";
            o << "\n";
        }
        o << "],\n";

        o << "\"col_status\":[\n";
        for (int ci = 0; ci < board->num_colors; ++ci) {
            o << "[";
            for (int c = 0; c < board->cols; ++c) {
                o << board->col_status(c, ci);
                if (c + 1 < board->cols) o << ",";
            }
            o << "]";
            if (ci + 1 < board->num_colors) o << ",";
            o << "\n";
        }
        o << "],\n";

        // 零件列表
        o << "\"parts\":[\n";
        for (int i = 0; i < (int)parts.size(); ++i) {
            const Part& p = parts[i];
            o << "{\"id\":"       << p.part_id
              << ",\"color\":"    << p.color_idx
              << ",\"row\":"      << p.row
              << ",\"col\":"      << p.col
              << ",\"on_board\":" << jbool(p.on_board)
              << ",\"fixed\":"    << jbool(p.fixed)
              << ",\"shape\":[";
            for (int r = 0; r < p.height(); ++r) {
                o << "[";
                for (int c = 0; c < p.width(); ++c) {
                    o << p.shape[r][c];
                    if (c + 1 < p.width()) o << ",";
                }
                o << "]";
                if (r + 1 < p.height()) o << ",";
            }
            o << "]}";
            if (i + 1 < (int)parts.size()) o << ",";
            o << "\n";
        }
        o << "],\n";

        // 解題提示格子（hint cells）
        o << "\"hint_cells\":[\n";
        {
            std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(solver_mutex));
            if (solver_found && solution_board) {
                bool first = true;
                for (int r = 0; r < solution_board->rows; ++r)
                    for (int c = 0; c < solution_board->cols; ++c) {
                        const Cell& sc = solution_board->grid[r][c];
                        if (sc.type >= 0) {
                            if (!first) o << ",";
                            o << "{\"r\":" << r << ",\"c\":" << c
                              << ",\"color\":" << sc.color_idx << "}";
                            first = false;
                        }
                    }
            }
        }
        o << "]\n}";
        return o.str();
    }

    // ── 查找零件 ──────────────────────────────────
    Part* find_part(int pid) {
        for (auto& p : parts)
            if (p.part_id == pid) return &p;
        return nullptr;
    }
    const Part* find_part(int pid) const {
        for (auto& p : parts)
            if (p.part_id == pid) return &p;
        return nullptr;
    }

private:
    // 從解析結果初始化
    void _init_from(GameData& gd, const std::string& name) {
        filepath      = name;
        board         = std::make_unique<Board>(gd.board);
        parts         = gd.parts;
        initial_parts = parts;
        initial_board_state = gd.board;
        won           = false;
        message       = "";
        message_type  = "info";
        solver_running = false;
        solver_done    = false;
        solver_found   = false;
        delete solution_board;
        solution_board = nullptr;
        touch();
    }

    // JSON 輔助：輸出 2D int 陣列
    void _json_int2d(std::ostringstream& o, const std::string& key,
                     const std::vector<std::vector<int>>& arr, int cnt) const {
        o << "\"" << key << "\":[\n";
        for (int ci = 0; ci < cnt; ++ci) {
            o << "[";
            for (int i = 0; i < (int)arr[ci].size(); ++i) {
                o << arr[ci][i];
                if (i + 1 < (int)arr[ci].size()) o << ",";
            }
            o << "]";
            if (ci + 1 < cnt) o << ",";
            o << "\n";
        }
        o << "],\n";
    }
};
