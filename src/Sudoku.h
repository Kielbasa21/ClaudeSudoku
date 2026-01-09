#pragma once

#include <array>
#include <random>
#include <vector>
#include <cstdint>

class Sudoku {
public:
    Sudoku();
    void clear();

    // Generate a puzzle with approximately `clues` filled (default ~35)
    void generate(int clues = 35);

    // Solve into `out` (returns true if solved)
    bool solve(std::array<int,81>& out) const;

    // Count number of solutions (stops after 2)
    int countSolutions() const;

    int get(int r, int c) const;
    void set(int r, int c, int v);
    void clearCell(int r,int c);

    void toggleNote(int r,int c,int v);
    uint16_t getNotes(int r,int c) const;
    void clearNotes(int r,int c);
    // Remove the most-recently added note from cell (r,c); returns true if removed
    bool removeLastNote(int r,int c);

    const std::array<int,81>& board() const { return m_board; }

private:
    std::array<int,81> m_board; // 0..80 row-major
    std::array<int,81> m_solution;
    std::array<uint16_t,81> m_notes; // bitmask for notes 1..9
    std::array<std::vector<int>,81> m_noteOrder; // tracks order of notes per cell

    mutable std::mt19937 m_rng;

    bool isValidPlacement(const std::array<int,81>& b, int pos, int val) const;
    bool fillFullBoard(std::array<int,81>& b);
    bool solveInternal(std::array<int,81>& b, int& solutions, int limit) const;
};
