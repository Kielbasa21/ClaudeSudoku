#include "Sudoku.h"
#include <algorithm>
#include <chrono>
#include <iterator>

Sudoku::Sudoku() {
    m_rng.seed((unsigned)std::chrono::high_resolution_clock::now().time_since_epoch().count());
    clear();
}

void Sudoku::clear() {
    m_board.fill(0);
    m_solution.fill(0);
    m_notes.fill(0);
    for (auto &v : m_noteOrder) v.clear();
}

int Sudoku::get(int r, int c) const { return m_board[r*9 + c]; }
void Sudoku::set(int r, int c, int v) { m_board[r*9 + c] = v; }
void Sudoku::clearCell(int r,int c) { m_board[r*9 + c] = 0; }

void Sudoku::toggleNote(int r,int c,int v) {
    if (v < 1 || v > 9) return;
    int pos = r*9 + c;
    uint16_t &mask = m_notes[pos];
    uint16_t bit = 1u << v;
    auto &order = m_noteOrder[pos];
    if (mask & bit) {
        // remove note
        mask &= ~bit;
        order.erase(std::remove(order.begin(), order.end(), v), order.end());
    } else {
        // add note and record order
        mask |= bit;
        if (std::find(order.begin(), order.end(), v) == order.end()) order.push_back(v);
    }
}
uint16_t Sudoku::getNotes(int r,int c) const { return m_notes[r*9 + c]; }
void Sudoku::clearNotes(int r,int c) { m_notes[r*9 + c] = 0; }

bool Sudoku::removeLastNote(int r,int c) {
    int pos = r*9 + c;
    auto &order = m_noteOrder[pos];
    if (order.empty()) return false;
    int last = order.back();
    order.pop_back();
    m_notes[pos] &= ~(1u << last);
    return true;
}

bool Sudoku::isValidPlacement(const std::array<int,81>& b, int pos, int val) const {
    int r = pos / 9;
    int c = pos % 9;
    for (int i = 0; i < 9; ++i) {
        if (b[r*9 + i] == val) return false;
        if (b[i*9 + c] == val) return false;
    }
    int br = (r/3)*3;
    int bc = (c/3)*3;
    for (int rr = 0; rr < 3; ++rr)
        for (int cc = 0; cc < 3; ++cc)
            if (b[(br+rr)*9 + (bc+cc)] == val) return false;
    return true;
}

bool Sudoku::fillFullBoard(std::array<int,81>& b) {
    // backtracking with random order
    for (int pos = 0; pos < 81; ++pos) {
        if (b[pos] == 0) {
            std::array<int,9> nums;
            for (int i=0;i<9;++i) nums[i]=i+1;
            std::shuffle(nums.begin(), nums.end(), m_rng);
            for (int i=0;i<9;++i) {
                if (isValidPlacement(b, pos, nums[i])) {
                    b[pos] = nums[i];
                    if (fillFullBoard(b)) return true;
                    b[pos] = 0;
                }
            }
            return false; // no valid placement
        }
    }
    return true; // full
}

bool Sudoku::solveInternal(std::array<int,81>& b, int& solutions, int limit) const {
    // find empty
    int bestPos = -1;
    int bestCount = 10;
    for (int pos=0; pos<81; ++pos) if (b[pos]==0) {
        int r=pos/9,c=pos%9;
        int count=0;
        for (int v=1;v<=9;++v) if (isValidPlacement(b,pos,v)) ++count;
        if (count==0) return false;
        if (count < bestCount) { bestCount = count; bestPos = pos; }
    }
    if (bestPos==-1) { ++solutions; return solutions>=1; } // solved found

    for (int v=1; v<=9; ++v) {
        if (!isValidPlacement(b,bestPos,v)) continue;
        b[bestPos] = v;
        if (solveInternal(b, solutions, limit)) {
            if (solutions >= limit) { b[bestPos]=0; return true; }
        }
        b[bestPos] = 0;
    }
    return false;
}

bool Sudoku::solve(std::array<int,81>& out) const {
    out = m_board;
    int solutions = 0;
    solveInternal(out, solutions, 1);
    if (solutions >= 1) {
        return true;
    }
    return false;
}

int Sudoku::countSolutions() const {
    std::array<int,81> tmp = m_board;
    int solutions = 0;
    solveInternal(tmp, solutions, 2);
    return solutions;
}

void Sudoku::generate(int clues) {
    // create full board
    std::array<int,81> b;
    b.fill(0);
    fillFullBoard(b);
    m_solution = b;
    // remove numbers until desired clues remain, ensuring unique solution
    std::vector<int> positions(81);
    for (int i=0;i<81;++i) positions[i]=i;
    std::shuffle(positions.begin(), positions.end(), m_rng);

    m_board = b;
    int to_remove = 81 - std::clamp(clues, 17, 81);
    for (int idx=0; idx<81 && to_remove>0; ++idx) {
        int pos = positions[idx];
        int backup = m_board[pos];
        m_board[pos] = 0;
        // create a temp copy and count solutions
        Sudoku tmp = *this;
        int sols = tmp.countSolutions();
        if (sols != 1) {
            m_board[pos] = backup; // revert
        } else {
            --to_remove;
        }
    }
    // clear notes
    m_notes.fill(0);
    for (auto &v : m_noteOrder) v.clear();
}
