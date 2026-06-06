/**
 * Part.h — 零件類別 (Part Class)
 *
 * 【遊戲規則 - 零件】
 *  每個零件由一個 0/1 二維陣列描述其形狀。
 *  1 代表佔據格子，0 代表空格（不佔格子）。
 *  零件可以順時針旋轉 90°（最多 4 種方向）。
 *  旋轉時中心為零件實際佔格區域的中心（非外框中心），
 *  確保旋轉後不會跑到全空的角落。
 */
#pragma once
#include <vector>
#include <string>
#include <utility>
#include <algorithm>

// ──────────────────────────────────────────────────
// Part：代表一個可放置的電路元件
// ──────────────────────────────────────────────────
class Part {
public:
    int  part_id;    // 零件編號（輸入順序，從 0 開始）
    int  color_idx;  // 顏色索引（0=綠色, 1=藍色, ...）

    // 形狀：shape[row][col]，1=佔格，0=空格
    std::vector<std::vector<int>> shape;

    // 目前在盤面上的位置（shape 左上角對應的盤面座標）
    // 若未放置則為 -1
    int  row = -1;
    int  col = -1;

    // 狀態旗標
    bool on_board = false;  // 是否已放置到盤面上
    bool fixed    = false;  // 是否為預先固定（不可移動）的零件

    // ── 建構子 ──────────────────────────────────────
    Part(int id, int ci, const std::vector<std::vector<int>>& sh)
        : part_id(id), color_idx(ci), shape(sh) {}

    Part(const Part&) = default;
    Part& operator=(const Part&) = default;

    // ── 尺寸查詢 ────────────────────────────────────
    int height() const { return (int)shape.size(); }
    int width()  const { return shape.empty() ? 0 : (int)shape[0].size(); }

    /**
     * cells() — 回傳相對於左上角 (row, col) 的所有佔格偏移量
     * 例如 L 型 [[1,0],[1,1]] → {(0,0),(1,0),(1,1)}
     */
    std::vector<std::pair<int,int>> cells() const {
        std::vector<std::pair<int,int>> res;
        for (int r = 0; r < height(); ++r)
            for (int c = 0; c < width(); ++c)
                if (shape[r][c]) res.push_back({r, c});
        return res;
    }

    /**
     * absolute_cells() — 回傳在盤面上的絕對座標
     * 前提：零件已放置（on_board == true）
     */
    std::vector<std::pair<int,int>> absolute_cells() const {
        std::vector<std::pair<int,int>> res;
        if (row < 0) return res;
        for (auto [dr, dc] : cells())
            res.push_back({row + dr, col + dc});
        return res;
    }

    // 零件佔格數量
    int cell_count() const {
        int cnt = 0;
        for (auto& r : shape) for (int v : r) cnt += v;
        return cnt;
    }

    /**
     * shape_key() — 形狀的字串鍵，用於旋轉去重
     * 例如 [[1,0],[1,1]] → "10|11|"
     */
    std::string shape_key() const {
        std::string k;
        for (auto& r : shape) {
            for (int v : r) k += (char)('0' + v);
            k += '|';
        }
        return k;
    }

    /**
     * rotate_cw() — 順時針旋轉 90°
     *
     * 【規則】旋轉後自動裁去全空的邊框行列，
     * 使旋轉中心維持在實際佔格區域，而非外框中心。
     * 這樣零件在旋轉時視覺中心不會跑到空格位置。
     *
     * 演算法：
     *   新形狀 [c][h-1-r] = 舊形狀 [r][c]
     *   之後再 trim() 去除全空邊框。
     */
    void rotate_cw() {
        int h = height(), w = width();
        std::vector<std::vector<int>> ns(w, std::vector<int>(h, 0));
        for (int r = 0; r < h; ++r)
            for (int c = 0; c < w; ++c)
                ns[c][h-1-r] = shape[r][c];
        shape = trim(ns);
    }

    /**
     * get_rotations() — 回傳最多 4 種不重複旋轉形狀
     * （有些形狀旋轉後相同，例如 2x2 正方形只有 1 種）
     */
    std::vector<std::vector<std::vector<int>>> get_rotations() const {
        std::vector<std::vector<std::vector<int>>> result;
        Part tmp(part_id, color_idx, shape);
        for (int rot = 0; rot < 4; ++rot) {
            std::string key = tmp.shape_key();
            bool dup = false;
            for (auto& prev : result) {
                // compare
                Part t2(0, 0, prev);
                if (t2.shape_key() == key) { dup = true; break; }
            }
            if (!dup) result.push_back(tmp.shape);
            tmp.rotate_cw();
        }
        return result;
    }

private:
    // ── 內部輔助：裁去全空邊框 ──────────────────────
    static bool row_zero(const std::vector<int>& v) {
        for (int x : v) if (x) return false;
        return true;
    }
    static bool col_zero(const std::vector<std::vector<int>>& s, int c) {
        for (auto& r : s) if (c < (int)r.size() && r[c]) return false;
        return true;
    }

    static std::vector<std::vector<int>> trim(std::vector<std::vector<int>> s) {
        // 去掉頂部全空行
        while (!s.empty() && row_zero(s.front())) s.erase(s.begin());
        // 去掉底部全空行
        while (!s.empty() && row_zero(s.back()))  s.pop_back();
        if (s.empty()) return {{1}};
        // 去掉左側全空列
        while (!s.empty() && col_zero(s, 0))
            for (auto& r : s) if (!r.empty()) r.erase(r.begin());
        // 去掉右側全空列
        while (!s.empty() && col_zero(s, (int)s[0].size()-1))
            for (auto& r : s) if (!r.empty()) r.pop_back();
        return s;
    }
};
