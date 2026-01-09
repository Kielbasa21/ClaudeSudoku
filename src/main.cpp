#include <SFML/Graphics.hpp>
#include <iostream>
#include <array>
#include <memory>
#include <fstream>
#include <exception>
#include <vector>
#include <filesystem>
#include <random>
#include "Sudoku.h"
#include <string>

int main() {
    std::ofstream log("sudoku_debug.log", std::ios::out | std::ios::trunc);
    auto L = [&](const std::string &s){ std::cerr << s << std::endl; if (log) { log << s << std::endl; log.flush(); } };
    // main body
    try {
        L("[debug] starting");
        Sudoku game;

        // Load puzzles from assets/puzzles.txt (one 81-char line per puzzle)
        std::vector<std::string> puzzles;
        const std::string puzzlesPath = "assets/puzzles.txt";
        if (std::filesystem::exists(puzzlesPath)) {
            std::ifstream pf(puzzlesPath);
            std::string line;
            while (std::getline(pf, line)) {
                // trim whitespace
                if ((int)line.size() >= 81) puzzles.push_back(line.substr(0,81));
            }
            L(std::string("[debug] loaded puzzles: ") + std::to_string((int)puzzles.size()));
        } else {
            L("[debug] puzzles file not found, will fallback to generator");
        }

        std::random_device rd;
        std::mt19937 mt(rd());
        int currentPuzzle = -1;

        // which cells are fixed (starting clues)
        std::array<bool,81> fixed{};
        int hintPos = -1; // index 0..80 for highlighted hint, -1 none

        auto applyPuzzle = [&](const std::string &p) {
            game.clear();
            hintPos = -1;
            for (int i=0;i<81 && i<(int)p.size();++i) {
                char ch = p[i];
                int r = i/9, c = i%9;
                if (ch >= '1' && ch <= '9') {
                    game.set(r,c,ch - '0');
                    fixed[i] = true;
                } else {
                    game.clearCell(r,c);
                    fixed[i] = false;
                }
                game.clearNotes(r,c);
            }
        };

        if (!puzzles.empty()) {
            std::uniform_int_distribution<int> dist(0,(int)puzzles.size()-1);
            currentPuzzle = dist(mt);
            applyPuzzle(puzzles[currentPuzzle]);
        } else {
            game.generate(35);
            // mark fixed cells from generated board
            for (int i=0;i<81;++i) {
                int r=i/9,c=i%9;
                fixed[i] = (game.get(r,c) != 0);
            }
        }

        auto isConflicting = [&](int rr, int cc)->bool {
            int v = game.get(rr,cc);
            if (v==0) return false;
            if (fixed[rr*9 + cc]) return false; // never highlight starting numbers
            // row
            for (int c=0;c<9;++c) if (c!=cc && game.get(rr,c)==v) return true;
            // col
            for (int r=0;r<9;++r) if (r!=rr && game.get(r,cc)==v) return true;
            // box
            int br=(rr/3)*3, bc=(cc/3)*3;
            for (int r=br;r<br+3;++r) for (int c=bc;c<bc+3;++c) if (!(r==rr && c==cc) && game.get(r,c)==v) return true;
            return false;
        };

    const int cellSize = 60;
    const int gridSize = cellSize * 9;
    const int margin = 20;
    const int winW = gridSize + margin*2;
    const int winH = gridSize + margin*2 + 60;

    L("[debug] creating window");
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u((unsigned)winW, (unsigned)winH)), "ClaudeSudoku");
    window.setFramerateLimit(60);
    L("[debug] window created");

    // Regenerate button
    sf::RectangleShape regenBtn;
    regenBtn.setSize(sf::Vector2f(140.f, 30.f));
    regenBtn.setPosition(sf::Vector2f((float)winW/2.f - 70.f, (float)margin + gridSize + 10.f));
    regenBtn.setFillColor(sf::Color(180,180,180));

    // (Hint button hidden for now)

    // Input Mode UI (Solve / Note) left of bottom area
    sf::RectangleShape solveBtn;
    solveBtn.setSize(sf::Vector2f(80.f, 30.f));
    solveBtn.setPosition(sf::Vector2f(10.f, (float)margin + gridSize + 28.f));
    solveBtn.setFillColor(sf::Color(200,200,200));
    sf::RectangleShape noteBtn;
    noteBtn.setSize(sf::Vector2f(80.f, 30.f));
    noteBtn.setPosition(sf::Vector2f(100.f, (float)margin + gridSize + 28.f));
    noteBtn.setFillColor(sf::Color(200,200,200));

    // Font handling: load the first .ttf found in assets/ as the embedded font.
    sf::Font font;
    bool fontLoaded = false;
    L("[debug] scanning assets/ for embedded .ttf fonts");
    try {
        for (auto &p : std::filesystem::directory_iterator("assets")) {
            if (!p.is_regular_file()) continue;
            auto ext = p.path().extension().string();
            for (auto &c : ext) c = (char)tolower(c);
            if (ext == ".ttf" || ext == ".otf") {
                auto fp = p.path().string();
                L(std::string("[debug] found font: ") + fp);
                if (font.openFromFile(fp)) {
                    fontLoaded = true;
                    L(std::string("[debug] loaded embedded font from: ") + fp);
                    break;
                } else {
                    L(std::string("[warn] failed to load font: ") + fp);
                }
            }
        }
    } catch (const std::exception &e) {
        L(std::string("[warn] error scanning assets/: ") + e.what());
    }
    if (!fontLoaded) L("[warn] no embedded font loaded; continuing with shape-only rendering");

    // create mode title text now that font availability is known
    std::unique_ptr<sf::Text> modeTitle;
    if (fontLoaded) {
        modeTitle = std::make_unique<sf::Text>(font);
        modeTitle->setString("Input Mode:");
        modeTitle->setCharacterSize(14);
        modeTitle->setFillColor(sf::Color::Black);
        modeTitle->setPosition(sf::Vector2f(10.f, (float)margin + gridSize + 6.f));
    }

    int selR = -1, selC = -1;
    bool noteMode = false;

    L("[debug] entering main loop");
    bool _dbg_firstLoop = true;
    int _dbg_loopCount = 0;
    // no minimal-draw code; always perform full drawing so UI is visible
    while (window.isOpen()) {
        ++_dbg_loopCount;
        int _dbg_eventsThisLoop = 0;
        if (_dbg_loopCount <= 20) {
            L(std::string("[debug] main loop iteration ") + std::to_string(_dbg_loopCount));
        }
        while (const std::optional<sf::Event> ev = window.pollEvent()) {
            ++_dbg_eventsThisLoop;
            const sf::Event& e = *ev;

            if (e.is<sf::Event::Closed>()) {
                L("[debug] received Closed event");
                window.close();
            }

            if (const auto* mb = e.getIf<sf::Event::MouseButtonPressed>()) {
                L("[debug] MouseButtonPressed event");
                if (mb->button == sf::Mouse::Button::Left) {
                    // absolute mouse coords
                    int ax = mb->position.x;
                    int ay = mb->position.y;

                    // check Solve/Note radio buttons
                    if (solveBtn.getGlobalBounds().contains(sf::Vector2f((float)ax, (float)ay))) {
                        noteMode = false;
                        L("[debug] Input Mode set: Solve");
                        continue;
                    }
                    if (noteBtn.getGlobalBounds().contains(sf::Vector2f((float)ax, (float)ay))) {
                        noteMode = true;
                        L("[debug] Input Mode set: Note");
                        continue;
                    }

                    // hint button is currently hidden/disabled

                    // check regenerate button click
                    if (regenBtn.getGlobalBounds().contains(sf::Vector2f((float)ax, (float)ay))) {
                        L("[debug] Regenerate button clicked");
                        if (!puzzles.empty()) {
                            int next = currentPuzzle;
                            if ((int)puzzles.size() > 1) {
                                std::uniform_int_distribution<int> dist(0,(int)puzzles.size()-1);
                                while (next == currentPuzzle) next = dist(mt);
                            }
                            currentPuzzle = next;
                            applyPuzzle(puzzles[currentPuzzle]);
                            hintPos = -1;
                        } else {
                            game.generate(35);
                            for (int i=0;i<81;++i) { int r=i/9,c=i%9; fixed[i] = (game.get(r,c) != 0); }
                            hintPos = -1;
                        }
                        continue; // don't treat as grid click
                    }

                    int mx = ax - margin;
                    int my = ay - margin;
                    if (mx>=0 && my>=0 && mx<gridSize && my<gridSize) {
                        selC = mx / cellSize;
                        selR = my / cellSize;
                    } else {
                        selR = selC = -1;
                    }
                }
            }

                if (const auto* kp = e.getIf<sf::Event::KeyPressed>()) {
                 L("[debug] KeyPressed event");
                 const auto key = kp->code;
                    if (key == sf::Keyboard::Key::N) {
                    game.generate(35);
                    for (int i=0;i<81;++i) { int r=i/9,c=i%9; fixed[i] = (game.get(r,c) != 0); }
                    hintPos = -1;
                } else if (key == sf::Keyboard::Key::Tab) {
                    noteMode = !noteMode;
                } else if (key == sf::Keyboard::Key::Backspace || key == sf::Keyboard::Key::Delete) {
                    if (selR>=0) {
                        if (noteMode) {
                            // remove the last note present (highest number)
                            uint16_t mask = game.getNotes(selR, selC);
                            bool removed = false;
                            for (int n = 9; n >= 1; --n) {
                                if (mask & (1u<<n)) {
                                    game.toggleNote(selR, selC, n);
                                    L(std::string("[debug] removed note ") + std::to_string(n) + " at " + std::to_string(selR) + "," + std::to_string(selC));
                                    removed = true;
                                    break;
                                }
                            }
                            if (!removed) L("[debug] no notes to remove in selected cell");
                        } else {
                            // Solve mode: clear the value if not fixed
                            if (!fixed[selR*9 + selC]) { game.clearCell(selR, selC); game.clearNotes(selR, selC); L("[debug] cleared cell"); }
                            else L("[debug] attempt to clear fixed cell ignored");
                        }
                        hintPos = -1;
                    }
                } else if (key >= sf::Keyboard::Key::Num1 && key <= sf::Keyboard::Key::Num9) {
                    int v = static_cast<int>(key) - static_cast<int>(sf::Keyboard::Key::Num0);
                    if (selR>=0) {
                        if (fixed[selR*9 + selC]) { L("[debug] attempt to change fixed cell ignored"); }
                        else {
                            if (noteMode) game.toggleNote(selR, selC, v);
                            else game.set(selR, selC, v);
                            hintPos = -1;
                        }
                    }
                } else if (key >= sf::Keyboard::Key::Numpad1 && key <= sf::Keyboard::Key::Numpad9) {
                    int v = static_cast<int>(key) - static_cast<int>(sf::Keyboard::Key::Numpad0);
                    if (selR>=0) {
                        if (fixed[selR*9 + selC]) { L("[debug] attempt to change fixed cell ignored"); }
                        else {
                            if (noteMode) game.toggleNote(selR, selC, v);
                            else game.set(selR, selC, v);
                            hintPos = -1;
                        }
                    }
                }
            }
        }
        if (_dbg_loopCount <= 20) L(std::string("[debug] events this loop: ") + std::to_string(_dbg_eventsThisLoop));

        window.clear(sf::Color(230,230,230));

        // full drawing path (no minimal-draw behavior)

        // draw background for grid
        sf::RectangleShape bg(sf::Vector2f((float)gridSize,(float)gridSize));
        bg.setPosition(sf::Vector2f((float)margin,(float)margin));
        bg.setFillColor(sf::Color::White);
        window.draw(bg);

        // highlight selected
        if (selR>=0) {
            sf::RectangleShape h(sf::Vector2f((float)cellSize-1,(float)cellSize-1));
            h.setPosition(sf::Vector2f((float)margin + selC*cellSize + 0.5f, (float)margin + selR*cellSize + 0.5f));
            h.setFillColor(sf::Color(200,230,255));
            window.draw(h);
        }

        // draw numbers and notes (text if font available, otherwise shapes)
        for (int r=0;r<9;++r) for (int c=0;c<9;++c) {
            int val = game.get(r,c);
            int x = margin + c*cellSize;
            int y = margin + r*cellSize;

            // draw conflict background if this cell is invalid (user-entered only)
            if (isConflicting(r,c)) {
                sf::RectangleShape err(sf::Vector2f((float)cellSize-1,(float)cellSize-1));
                err.setPosition(sf::Vector2f((float)x + 0.5f, (float)y + 0.5f));
                err.setFillColor(sf::Color(180,80,80));
                window.draw(err);
            }

            if (val!=0) {
                if (fontLoaded) {
                    sf::Text t(font);
                    t.setString(std::to_string(val));
                    t.setCharacterSize(32);
                    t.setFillColor(sf::Color::Black);
                    if (fixed[r*9 + c]) t.setStyle(sf::Text::Bold); else t.setStyle(sf::Text::Regular);
                    auto b = t.getLocalBounds();
                    float px = (float)x + (cellSize - b.size.x) / 2.f - b.position.x;
                    float py = (float)y + (cellSize - b.size.y) / 2.f - b.position.y - 4.f;
                    t.setPosition(sf::Vector2f(px, py));
                    window.draw(t);
                } else {
                    sf::RectangleShape marker(sf::Vector2f((float)cellSize*0.5f, (float)cellSize*0.5f));
                    marker.setPosition(sf::Vector2f((float)x + cellSize*0.25f, (float)y + cellSize*0.25f));
                    if (fixed[r*9 + c]) marker.setFillColor(sf::Color(60,60,60)); else marker.setFillColor(sf::Color::Black);
                    window.draw(marker);
                }
            }

            // draw notes
            uint16_t notes = game.getNotes(r,c);
            if (notes) {
                if (fontLoaded) {
                    const int noteSize = 10;
                    for (int n=1;n<=9;++n) if (notes & (1u<<n)) {
                        int idx = n-1;
                        int col = idx % 3;
                        int row = idx / 3;
                        sf::Text nt(font);
                        nt.setString(std::string(1, char('0' + n)));
                        nt.setCharacterSize(noteSize);
                        nt.setFillColor(sf::Color(120,120,120));
                        auto nb = nt.getLocalBounds();
                        float nx = (float)x + 6.f + col * ((cellSize - 12.f) / 3.f) - nb.position.x;
                        float ny = (float)y + 6.f + row * ((cellSize - 12.f) / 3.f) - nb.position.y;
                        nt.setPosition(sf::Vector2f(nx, ny));
                        window.draw(nt);
                    }
                } else {
                    const float dotSize = 4.f;
                    for (int n=1;n<=9;++n) if (notes & (1u<<n)) {
                        int idx = n-1;
                        float dx = (float)x + 6.f + (idx % 3) * (dotSize + 6.f);
                        float dy = (float)y + cellSize - 18.f + (idx/3) * (dotSize + 4.f);
                        sf::RectangleShape dot(sf::Vector2f(dotSize, dotSize));
                        dot.setPosition(sf::Vector2f(dx, dy));
                        dot.setFillColor(sf::Color(120,120,120));
                        window.draw(dot);
                    }
                }
            }
        }

        // draw Input Mode UI (Solve / Note)
        if (noteMode) { noteBtn.setFillColor(sf::Color(160,200,160)); solveBtn.setFillColor(sf::Color(200,200,200)); }
        else { solveBtn.setFillColor(sf::Color(160,200,160)); noteBtn.setFillColor(sf::Color(200,200,200)); }
        window.draw(solveBtn);
        window.draw(noteBtn);
        if (fontLoaded) {
            sf::Text sl(font); sl.setString("Solve"); sl.setCharacterSize(13); sl.setFillColor(sf::Color::Black);
            auto sb = sl.getLocalBounds();
            sl.setPosition(sf::Vector2f(solveBtn.getPosition().x + 10.f - sb.position.x, solveBtn.getPosition().y + 6.f - sb.position.y));
            window.draw(sl);
            sf::Text nl(font); nl.setString("Note"); nl.setCharacterSize(13); nl.setFillColor(sf::Color::Black);
            auto nb = nl.getLocalBounds();
            nl.setPosition(sf::Vector2f(noteBtn.getPosition().x + 18.f - nb.position.x, noteBtn.getPosition().y + 6.f - nb.position.y));
            window.draw(nl);
        }

        // grid lines
        for (int i=0;i<=9;++i) {
            sf::RectangleShape line;
            if (i%3==0) line.setSize(sf::Vector2f((float)gridSize, 3.f)); else line.setSize(sf::Vector2f((float)gridSize, 1.f));
            line.setPosition(sf::Vector2f((float)margin, (float)margin + i*cellSize - (i%3==0?1.5f:0.5f)));
            line.setFillColor(sf::Color::Black);
            window.draw(line);

            if (i%3==0) line.setSize(sf::Vector2f(3.f, (float)gridSize)); else line.setSize(sf::Vector2f(1.f, (float)gridSize));
            line.setPosition(sf::Vector2f((float)margin + i*cellSize - (i%3==0?1.5f:0.5f), (float)margin));
            window.draw(line);
        }

        // (instruction and mode text removed to avoid overlap with the button)

        // draw regenerate button
        window.draw(regenBtn);
        if (fontLoaded) {
            sf::Text rl(font);
            rl.setString("New Puzzle");
            rl.setCharacterSize(14);
            rl.setFillColor(sf::Color::Black);
            auto rbpos = regenBtn.getPosition();
            auto rbsize = regenBtn.getSize();
            auto rb = rl.getLocalBounds();
            rl.setPosition(sf::Vector2f(rbpos.x + (rbsize.x - rb.size.x)/2.f - rb.position.x,
                                        rbpos.y + (rbsize.y - rb.size.y)/2.f - rb.position.y));
            window.draw(rl);
        }

        window.display();
        if (_dbg_loopCount <= 20) L(std::string("[debug] end of loop iteration ") + std::to_string(_dbg_loopCount));
    } // end while(window.isOpen())

    L("[debug] main loop exited");
    L("[debug] shutting down normally");
    return 0;
    } catch (const std::exception &ex) {
        L(std::string("[error] uncaught exception: ") + ex.what());
        return 2;
    } catch (...) {
        L("[error] uncaught unknown exception");
        return 3;
    }
} // end main
