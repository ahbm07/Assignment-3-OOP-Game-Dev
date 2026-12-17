// GamesGUI.cpp
// Unified Win32 GUI for the CS213 Board Game Suite
// Drives all games through bgf::GameEngine<char> (submit_move + step_ai)
// without modifying BoardGame_Framework.h or any existing game/AI class.

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

// Unchanged framework header
#include "BoardGame_Framework.h"

// Unchanged game & AI headers
#include "NumericalBoard.h"
#include "MemoryBoard.h"
#include "4Board.h"
#include "4AI.h"
#include "Pyramidboard.h"
#include "PyramidAI.h"
#include "FiveByFiveGame.h"
#include "WordTicTacToe.h"
#include "SUS.h"
#include "ObstacleBoard.h"
#include "MiserGame.h"
#include "FNR.h"
#include "DiamondGame.h"
#include "XO_Game.h"

namespace {

    // ==================== Constants & Control IDs ====================

    constexpr int CLIENT_W = 940;
    constexpr int CLIENT_H = 680;
    constexpr int SIDEBAR_W = 280;

    constexpr int ID_GAME_BASE   = 1000; // 1000..1011 (12 games)
    constexpr int ID_START_BTN   = 1100;
    constexpr int ID_P1_NAME     = 1101;
    constexpr int ID_P1_TYPE     = 1102;
    constexpr int ID_P2_NAME     = 1103;
    constexpr int ID_P2_TYPE     = 1104;
    constexpr int ID_CELL_BASE   = 1200; // 1200..1248 (7x7 button pool)
    constexpr int ID_DIGIT_BASE  = 1300; // 1301..1309 (Numerical digits 1..9)
    constexpr int ID_LETTER_BASE = 1400; // 1400..1425 (Word letters A..Z)

    constexpr UINT_PTR TIMER_AI = 1;

    constexpr int DIGIT_ORDER[9] = { 1, 3, 5, 7, 9, 2, 4, 6, 8 };

    // ==================== Color Palette ====================

    constexpr COLORREF COL_SIDEBAR    = RGB(26, 34, 56);
    constexpr COLORREF COL_SIDEBAR_HI = RGB(41, 53, 84);
    constexpr COLORREF COL_ACCENT     = RGB(37, 99, 235);
    constexpr COLORREF COL_ACCENT_DK  = RGB(29, 78, 216);
    constexpr COLORREF COL_ACCENT_LT  = RGB(96, 165, 250);
    constexpr COLORREF COL_CANVAS     = RGB(244, 246, 250);
    constexpr COLORREF COL_CARD       = RGB(255, 255, 255);
    constexpr COLORREF COL_BORDER     = RGB(203, 213, 225);
    constexpr COLORREF COL_TEXT_DARK  = RGB(26, 34, 56);
    constexpr COLORREF COL_TEXT_MUTED = RGB(90, 101, 125);
    constexpr COLORREF COL_TEXT_LIGHT = RGB(226, 232, 240);
    constexpr COLORREF COL_TEXT_SUB   = RGB(148, 163, 184);

    // Piece themes (Player 1 = Blue, Player 2 = Coral Red)
    constexpr COLORREF COL_P1_TEXT    = RGB(29, 78, 216);
    constexpr COLORREF COL_P1_BG      = RGB(239, 246, 255);
    constexpr COLORREF COL_P1_BORDER  = RGB(147, 197, 253);

    constexpr COLORREF COL_P2_TEXT    = RGB(220, 38, 38);
    constexpr COLORREF COL_P2_BG      = RGB(254, 242, 242);
    constexpr COLORREF COL_P2_BORDER  = RGB(252, 165, 165);

    constexpr COLORREF COL_WORD_TEXT  = RGB(49, 46, 129);
    constexpr COLORREF COL_WORD_BG    = RGB(238, 242, 255);
    constexpr COLORREF COL_WORD_BDR   = RGB(165, 180, 252);

    constexpr COLORREF COL_MEM_TEXT   = RGB(109, 40, 217);
    constexpr COLORREF COL_MEM_BG     = RGB(237, 233, 254);
    constexpr COLORREF COL_MEM_BDR    = RGB(196, 181, 253);

    constexpr COLORREF COL_OBS_BG     = RGB(51, 65, 85);
    constexpr COLORREF COL_OBS_TEXT   = RGB(203, 213, 225);

    constexpr COLORREF COL_FNR_FRAME  = RGB(30, 58, 138);
    constexpr COLORREF COL_FNR_P1     = RGB(59, 130, 246);
    constexpr COLORREF COL_FNR_P2     = RGB(239, 68, 68);

    // ==================== Game Catalog ====================

    enum class GameId {
        NUMERICAL = 0,
        MEMORY,
        FOUR_4X4,
        PYRAMID,
        FIVE_X_FIVE,
        WORD,
        SUS,
        OBSTACLES,
        MISERE,
        FNR,
        DIAMOND,
        CLASSIC_XO,
        COUNT
    };

    struct GameSpec {
        GameId id;
        const char* menuLabel;
        const char* title;
        const char* rules;
        const char* footerHint;
        const char* p1Label;
        const char* p2Label;
        const char* p1DefaultName;
        const char* p2DefaultName;
        int rows;
        int cols;
        int cellSize;
        int cellGap;
        bool hasSmartAI;
    };

    constexpr int NUM_GAMES = static_cast<int>(GameId::COUNT);

    const GameSpec GAME_SPECS[NUM_GAMES] = {
        { GameId::NUMERICAL,   "1. Numerical X-O",     "Numerical Tic-Tac-Toe (3x3)",
          "P1 uses odd (1,3,5,7,9), P2 uses even (2,4,6,8). First line summing to 15 wins.",
          "", "P1 Odd", "P2 Eve", "Player 1", "Player 2", 3, 3, 122, 8, false },

        { GameId::MEMORY,      "2. Memory X-O",        "Memory Tic-Tac-Toe (3x3)",
          "Marks are hidden ('?') right after placement. Remember positions to get 3 in a row!",
          "All placed marks stay hidden until the game ends, then reveal on Game Over.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 3, 3, 122, 8, false },

        { GameId::FOUR_4X4,    "3. 4x4 X-O",           "4x4 Four-in-a-Row",
          "Place X or O on the 4x4 grid. First to align 4 marks in a row, col, or diagonal wins.",
          "Smart AI uses bitboard negamax with memoization.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 4, 4, 98, 7, true },

        { GameId::PYRAMID,     "4. Pyramid X-O",       "Pyramid Tic-Tac-Toe",
          "Play on the 9-cell pyramid. First to get 3 in a row horizontally, vertically, or diagonally wins.",
          "Smart AI uses alpha-beta negamax search.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 3, 5, 104, 8, true },

        { GameId::FIVE_X_FIVE, "5. 5x5 X-O",           "5x5 Tic-Tac-Toe",
          "Play 24 moves (1 cell stays empty). Most 3-in-a-row sequences wins!",
          "Score tracks overlapping 3-in-a-row lines for X and O live.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 5, 5, 78, 6, false },

        { GameId::WORD,        "6. Word X-O",          "Word Tic-Tac-Toe (3x3)",
          "Place letters A-Z to form a valid 3-letter word (forward or reverse) from dic.txt.",
          "", "P1", "P2", "Player 1", "Player 2", 3, 3, 122, 8, false },

        { GameId::SUS,         "7. SUS X-O",           "SUS Game (3x3)",
          "Player S and Player U fill the grid. Highest count of S-U-S sequences at move 9 wins.",
          "Tip: Smart AI on move 1 can take a moment in Debug builds (fast in Release).",
          "P1 (S)", "P2 (U)", "Player S", "Player U", 3, 3, 122, 8, true },

        { GameId::OBSTACLES,   "8. Obstacles X-O",     "Obstacles Tic-Tac-Toe (6x6)",
          "Two random obstacles (#) spawn after every round. First to align 4 in a row wins.",
          "Blocked (#) cells cannot be played by either player.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 6, 6, 66, 5, false },

        { GameId::MISERE,      "9. Misere X-O",        "Misere Tic-Tac-Toe (Inverse 3x3)",
          "Avoid 3 in a row! Completing 3 of your own marks makes you LOSE immediately.",
          "Smart AI uses full minimax search to avoid forcing itself into 3 in a row.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 3, 3, 122, 8, true },

        { GameId::FNR,         "10. Connect 4 (FNR)",  "Four-in-a-Row (6x7 Gravity)",
          "Click any column to drop your disc to the lowest empty slot. Align 4 to win!",
          "Smart AI uses depth-5 minimax preferring center columns.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 6, 7, 66, 5, true },

        { GameId::DIAMOND,     "11. Diamond X-O",      "Diamond Tic-Tac-Toe (25 cells)",
          "Win by simultaneously forming a line of 3 AND a line of 4 in different directions.",
          "Tip: Build in Release mode for fastest Diamond Smart AI moves.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 7, 7, 57, 4, true },

        { GameId::CLASSIC_XO,  "12. Classic X-O",      "Classic Tic-Tac-Toe (3x3)",
          "Standard 3x3 Tic-Tac-Toe. First to align 3 marks wins.",
          "Smart AI uses unbeatable minimax search.",
          "P1 (X)", "P2 (O)", "Player X", "Player O", 3, 3, 122, 8, true }
    };

    enum class StatusTone { INFO, P1, P2, WIN, DRAW, WARN };

    // ==================== Global Application State ====================

    HWND g_mainHwnd = nullptr;
    HWND g_gameBtns[NUM_GAMES] = {};
    HWND g_p1NameEdit = nullptr;
    HWND g_p1TypeCombo = nullptr;
    HWND g_p2NameEdit = nullptr;
    HWND g_p2TypeCombo = nullptr;
    HWND g_startBtn = nullptr;
    HWND g_cellBtns[7][7] = {};
    HWND g_digitBtns[10] = {};   // index 1..9 used
    HWND g_letterBtns[26] = {};  // index 0..25 ('A'..'Z')

    // Fonts
    HFONT g_fontTitle = nullptr;
    HFONT g_fontSubtitle = nullptr;
    HFONT g_fontSection = nullptr;
    HFONT g_fontUI = nullptr;
    HFONT g_fontUIBold = nullptr;
    HFONT g_fontSmall = nullptr;
    HFONT g_fontCellBig = nullptr;
    HFONT g_fontCellMed = nullptr;
    HFONT g_fontCellSmall = nullptr;

    // Brushes
    HBRUSH g_brSidebar = nullptr;
    HBRUSH g_brCanvas = nullptr;
    HBRUSH g_brCard = nullptr;

    // Layout rects for painting
    RECT g_statusRect = { 300, 94, 920, 136 };
    RECT g_boardFrameRect = {};
    bool g_drawFnrFrame = false;

    // Game engine & state
    GameId g_currentGame = GameId::CLASSIC_XO;
    std::unique_ptr<bgf::GameEngine<char>> g_game;
    std::string g_statusText;
    StatusTone g_statusTone = StatusTone::INFO;
    bool g_aiBusy = false;
    bool g_gameOverShown = false;
    bool g_wordDicFound = true;
    int g_selectedDigit = 1;
    char g_selectedLetter = 'A';
    int g_susScoreS = 0;
    int g_susScoreU = 0;

    // ==================== Helpers ====================

    const GameSpec& CurrentSpec() {
        return GAME_SPECS[static_cast<int>(g_currentGame)];
    }

    bool IsValidCell(GameId id, int r, int c) {
        if (id == GameId::PYRAMID) {
            return (r == 0 && c == 2) ||
                   (r == 1 && c >= 1 && c <= 3) ||
                   (r == 2 && c >= 0 && c <= 4);
        }
        if (id == GameId::DIAMOND) {
            return std::abs(r - 3) + std::abs(c - 3) <= 3;
        }
        const GameSpec& spec = GAME_SPECS[static_cast<int>(id)];
        return r >= 0 && r < spec.rows && c >= 0 && c < spec.cols;
    }

    std::string Trim(const std::string& s) {
        size_t first = s.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = s.find_last_not_of(" \t\r\n");
        return s.substr(first, last - first + 1);
    }

    std::string GetEditText(HWND edit, const std::string& fallback) {
        char buf[64] = {};
        GetWindowTextA(edit, buf, static_cast<int>(sizeof(buf) - 1));
        std::string trimmed = Trim(buf);
        return trimmed.empty() ? fallback : trimmed;
    }

    bgf::PlayerType GetComboType(HWND combo) {
        int sel = static_cast<int>(SendMessageA(combo, CB_GETCURSEL, 0, 0));
        if (sel == 1) return bgf::PlayerType::RANDOM;
        if (sel == 2 && CurrentSpec().hasSmartAI) return bgf::PlayerType::AI;
        return bgf::PlayerType::HUMAN;
    }

    void PopulateTypeCombo(HWND combo, bool hasSmartAI, int desiredSel) {
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);
        SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Human"));
        SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Random"));
        if (hasSmartAI) {
            SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("Smart AI"));
        }
        int maxIdx = hasSmartAI ? 2 : 1;
        if (desiredSel < 0) desiredSel = 0;
        if (desiredSel > maxIdx) desiredSel = 1; // fallback from Smart AI -> Random
        SendMessageA(combo, CB_SETCURSEL, desiredSel, 0);
    }

    void SetStatus(const std::string& text, StatusTone tone) {
        g_statusText = text;
        g_statusTone = tone;
        if (g_mainHwnd) {
            InvalidateRect(g_mainHwnd, &g_statusRect, FALSE);
        }
    }

    // Tracks live S-U-S sequences using the exact same rules as bgf::SUSBoard::update_board
    void UpdateSUSScoreFromDiff(const std::vector<std::vector<char>>& before,
                                const std::vector<std::vector<char>>& after) {
        int placedR = -1, placedC = -1;
        char sym = ' ';
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (before[r][c] == ' ' && after[r][c] != ' ') {
                    placedR = r;
                    placedC = c;
                    sym = after[r][c];
                }
            }
        }
        if (placedR < 0) return;

        auto inB = [](int r, int c) { return r >= 0 && r < 3 && c >= 0 && c < 3; };
        const int dir[4][2] = { {-1, -1}, {1, -1}, {0, 1}, {1, 0} };

        if (sym == 'U') {
            for (int i = 0; i < 4; ++i) {
                int a = placedR + dir[i][0], b = placedC + dir[i][1];
                int c = placedR - dir[i][0], d = placedC - dir[i][1];
                if (inB(a, b) && inB(c, d) && after[a][b] == 'S' && after[c][d] == 'S') {
                    ++g_susScoreU;
                }
            }
        } else if (sym == 'S') {
            for (int i = 0; i < 4; ++i) {
                for (int k : { 1, -1 }) {
                    int a = placedR + k * dir[i][0], b = placedC + k * dir[i][1];
                    int c = placedR + 2 * k * dir[i][0], d = placedC + 2 * k * dir[i][1];
                    if (inB(a, b) && inB(c, d) && after[a][b] == 'U' && after[c][d] == 'S') {
                        ++g_susScoreS;
                    }
                }
            }
        }
    }

    bool IsDigitUsed(int d) {
        if (!g_game) return false;
        const auto& m = g_game->get_board().get_board_matrix();
        char ch = static_cast<char>('0' + d);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (m[r][c] == ch) return true;
            }
        }
        return false;
    }

    bool IsNumericalOddTurn() {
        return g_game && (g_game->get_board().get_n_moves() % 2 == 0);
    }

    void EnsureValidSelectedDigit() {
        if (g_currentGame != GameId::NUMERICAL || !g_game) return;
        bool wantOdd = IsNumericalOddTurn();
        if (g_selectedDigit >= 1 && g_selectedDigit <= 9 &&
            ((g_selectedDigit % 2 == 1) == wantOdd) &&
            !IsDigitUsed(g_selectedDigit)) {
            return;
        }
        for (int d = (wantOdd ? 1 : 2); d <= 9; d += 2) {
            if (!IsDigitUsed(d)) {
                g_selectedDigit = d;
                return;
            }
        }
    }

    void RefreshPickerButtons() {
        if (g_currentGame == GameId::NUMERICAL) {
            for (int d = 1; d <= 9; ++d) {
                InvalidateRect(g_digitBtns[d], nullptr, FALSE);
            }
        } else if (g_currentGame == GameId::WORD) {
            for (int i = 0; i < 26; ++i) {
                InvalidateRect(g_letterBtns[i], nullptr, FALSE);
            }
        }
    }

    void RefreshBoardButtons() {
        const GameSpec& spec = CurrentSpec();
        for (int r = 0; r < spec.rows; ++r) {
            for (int c = 0; c < spec.cols; ++c) {
                if (IsValidCell(g_currentGame, r, c)) {
                    InvalidateRect(g_cellBtns[r][c], nullptr, FALSE);
                }
            }
        }
    }

    // ==================== Factory Methods ====================

    std::shared_ptr<bgf::Board<char>> CreateBoard(GameId id) {
        switch (id) {
        case GameId::NUMERICAL:   return std::make_shared<bgf::NumericalBoard>();
        case GameId::MEMORY:      return std::make_shared<bgf::MemoryBoard>();
        case GameId::FOUR_4X4:    return std::make_shared<bgf::FourInARowBoard>();
        case GameId::PYRAMID:     return std::make_shared<bgf::PyramidBoard>();
        case GameId::FIVE_X_FIVE: return std::make_shared<FiveByFiveBoard>();
        case GameId::WORD:        return std::make_shared<WordTicTacToeBoard>();
        case GameId::SUS:         return std::make_shared<bgf::SUSBoard>();
        case GameId::OBSTACLES:   return std::make_shared<bgf::ObstacleBoard>();
        case GameId::MISERE:      return std::make_shared<MiserBoard>();
        case GameId::FNR:         return std::make_shared<bgf::FNRBoard>();
        case GameId::DIAMOND:     return std::make_shared<DiamondBoard>();
        case GameId::CLASSIC_XO:
        default:                  return std::make_shared<XOBoard>();
        }
    }

    std::shared_ptr<bgf::Player<char>> CreatePlayer(GameId id, const std::string& name,
                                                    char symbol, bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            switch (id) {
            case GameId::FOUR_4X4:   return std::make_shared<bgf::FourSmartPlayer>(name, symbol);
            case GameId::PYRAMID:    return std::make_shared<bgf::SmartPlayer>(name, symbol);
            case GameId::SUS:        return std::make_shared<bgf::SUSMinimaxPlayer>(name, symbol);
            case GameId::MISERE:     return std::make_shared<MiserMinimaxPlayer>(name, symbol);
            case GameId::FNR:        return std::make_shared<bgf::FNRMinimaxPlayer>(name, symbol);
            case GameId::DIAMOND:    return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
            case GameId::CLASSIC_XO: return std::make_shared<XOMinimaxPlayer>(name, symbol);
            default:                 return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            }
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    std::array<char, 2> PlayerSymbols(GameId id) {
        if (id == GameId::NUMERICAL) return { static_cast<char>(1), static_cast<char>(2) };
        if (id == GameId::SUS)       return { 'S', 'U' };
        if (id == GameId::WORD)      return { 'A', 'A' };
        return { 'X', 'O' };
    }

    // ==================== Layout & Screen Updates ====================

    void ApplyBoardLayout(HWND hwnd) {
        const GameSpec& spec = CurrentSpec();

        // Hide all pooled cells first
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                ShowWindow(g_cellBtns[r][c], SW_HIDE);
            }
        }

        // Center board inside (x: 300..920, y: 148..592)
        const int areaLeft = 300, areaTop = 148, areaW = 620, areaH = 444;
        int totalW = spec.cols * spec.cellSize + (spec.cols - 1) * spec.cellGap;
        int totalH = spec.rows * spec.cellSize + (spec.rows - 1) * spec.cellGap;
        int startX = areaLeft + (areaW - totalW) / 2;
        int startY = areaTop + (areaH - totalH) / 2;

        g_drawFnrFrame = (g_currentGame == GameId::FNR);
        g_boardFrameRect = { startX - 10, startY - 10, startX + totalW + 10, startY + totalH + 10 };

        for (int r = 0; r < spec.rows; ++r) {
            for (int c = 0; c < spec.cols; ++c) {
                if (!IsValidCell(g_currentGame, r, c)) continue;
                int x = startX + c * (spec.cellSize + spec.cellGap);
                int y = startY + r * (spec.cellSize + spec.cellGap);
                MoveWindow(g_cellBtns[r][c], x, y, spec.cellSize, spec.cellSize, TRUE);
                ShowWindow(g_cellBtns[r][c], SW_SHOW);
            }
        }

        // Show/hide Numerical digit tray
        bool showDigits = (g_currentGame == GameId::NUMERICAL);
        for (int d = 1; d <= 9; ++d) {
            ShowWindow(g_digitBtns[d], showDigits ? SW_SHOW : SW_HIDE);
        }

        // Show/hide Word letter tray
        bool showLetters = (g_currentGame == GameId::WORD);
        for (int i = 0; i < 26; ++i) {
            ShowWindow(g_letterBtns[i], showLetters ? SW_SHOW : SW_HIDE);
        }

        InvalidateRect(hwnd, nullptr, TRUE);
    }

    void UpdateScreen(HWND hwnd) {
        if (!g_game) return;

        bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);
        if (g_currentGame == GameId::NUMERICAL && !isOver) {
            EnsureValidSelectedDigit();
        }

        RefreshBoardButtons();
        RefreshPickerButtons();

        if (isOver) {
            KillTimer(hwnd, TIMER_AI);
            std::string msg = g_game->get_status_message();

            if (g_currentGame == GameId::FIVE_X_FIVE) {
                const auto* b5 = dynamic_cast<const FiveByFiveBoard*>(&g_game->get_board());
                if (b5) {
                    msg += "   (X: " + std::to_string(b5->count_threes('X')) +
                           "  |  O: " + std::to_string(b5->count_threes('O')) + ")";
                }
            } else if (g_currentGame == GameId::SUS) {
                msg += "   (S: " + std::to_string(g_susScoreS) +
                       "  |  U: " + std::to_string(g_susScoreU) + ")";
            }

            StatusTone tone = (g_game->get_status() == bgf::GameStatus::DRAW)
                              ? StatusTone::DRAW : StatusTone::WIN;
            SetStatus(msg, tone);
            UpdateWindow(hwnd);

            if (!g_gameOverShown) {
                g_gameOverShown = true;
                MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
            }
            return;
        }

        // Build in-progress status banner text
        const bgf::Player<char>& cur = g_game->get_current_player();
        bool isP1Turn = (g_game->get_board().get_n_moves() % 2 == 0);
        // Note: Obstacles increments n_moves by 2 when spawning obstacles, which keeps parity intact
        std::string text = "Turn: " + cur.get_name();

        if (g_currentGame == GameId::NUMERICAL) {
            text += isP1Turn ? "  [Odd: 1,3,5,7,9]" : "  [Even: 2,4,6,8]";
            text += "   |   Selected: " + std::to_string(g_selectedDigit);
        } else if (g_currentGame == GameId::WORD) {
            text += std::string("   |   Selected letter: ") + g_selectedLetter;
            if (!g_wordDicFound) {
                text = "WARNING: dic.txt not found! Place dic.txt beside the project/exe.";
            }
        } else if (g_currentGame == GameId::FIVE_X_FIVE) {
            const auto* b5 = dynamic_cast<const FiveByFiveBoard*>(&g_game->get_board());
            text += std::string(" (") + cur.get_symbol() + ")";
            if (b5) {
                text += "   |   3s -> X: " + std::to_string(b5->count_threes('X')) +
                        "  O: " + std::to_string(b5->count_threes('O')) +
                        "   |   Move " + std::to_string(b5->get_n_moves()) + "/24";
            }
        } else if (g_currentGame == GameId::SUS) {
            text += std::string(" (") + cur.get_symbol() + ")" +
                    "   |   SUS Score -> S: " + std::to_string(g_susScoreS) +
                    "  U: " + std::to_string(g_susScoreU);
        } else {
            text += std::string(" (") + cur.get_symbol() + ")";
        }

        if (cur.get_type() != bgf::PlayerType::HUMAN) {
            text += "  —  thinking...";
            SetStatus(text, StatusTone::WARN);
        } else if (g_currentGame == GameId::WORD && !g_wordDicFound) {
            SetStatus(text, StatusTone::WARN);
        } else {
            SetStatus(text, isP1Turn ? StatusTone::P1 : StatusTone::P2);
        }
    }

    void MaybeScheduleAI(HWND hwnd) {
        if (!g_game || g_game->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            SetTimer(hwnd, TIMER_AI, 160, nullptr);
        }
    }

    void StartGame(HWND hwnd) {
        KillTimer(hwnd, TIMER_AI);
        g_aiBusy = false;
        g_gameOverShown = false;
        g_susScoreS = 0;
        g_susScoreU = 0;
        g_selectedDigit = 1;
        g_selectedLetter = 'A';

        if (g_currentGame == GameId::WORD) {
            std::ifstream test("dic.txt");
            g_wordDicFound = test.is_open();
        } else {
            g_wordDicFound = true;
        }

        const GameSpec& spec = CurrentSpec();
        auto syms = PlayerSymbols(g_currentGame);
        std::string p1Name = GetEditText(g_p1NameEdit, spec.p1DefaultName);
        std::string p2Name = GetEditText(g_p2NameEdit, spec.p2DefaultName);
        bgf::PlayerType p1Type = GetComboType(g_p1TypeCombo);
        bgf::PlayerType p2Type = GetComboType(g_p2TypeCombo);

        auto board = CreateBoard(g_currentGame);
        auto p1 = CreatePlayer(g_currentGame, p1Name, syms[0], p1Type);
        auto p2 = CreatePlayer(g_currentGame, p2Name, syms[1], p2Type);

        std::array<std::shared_ptr<bgf::Player<char>>, 2> players = { p1, p2 };
        g_game = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);

        ApplyBoardLayout(hwnd);
        UpdateScreen(hwnd);
        UpdateWindow(hwnd);
        MaybeScheduleAI(hwnd);
    }

    void SelectGame(HWND hwnd, GameId newGame) {
        KillTimer(hwnd, TIMER_AI);
        int oldP1 = static_cast<int>(SendMessageA(g_p1TypeCombo, CB_GETCURSEL, 0, 0));
        int oldP2 = static_cast<int>(SendMessageA(g_p2TypeCombo, CB_GETCURSEL, 0, 0));

        g_currentGame = newGame;
        const GameSpec& spec = CurrentSpec();

        SetWindowTextA(g_p1NameEdit, spec.p1DefaultName);
        SetWindowTextA(g_p2NameEdit, spec.p2DefaultName);
        PopulateTypeCombo(g_p1TypeCombo, spec.hasSmartAI, oldP1);
        PopulateTypeCombo(g_p2TypeCombo, spec.hasSmartAI, oldP2);

        for (int i = 0; i < NUM_GAMES; ++i) {
            InvalidateRect(g_gameBtns[i], nullptr, FALSE);
        }

        StartGame(hwnd);
    }

    void HandleCellClick(HWND hwnd, int row, int col) {
        if (!g_game || g_aiBusy) return;
        if (g_game->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
        if (!IsValidCell(g_currentGame, row, col)) return;

        // Connect Four (FNR): clicking any slot in a column drops to the lowest empty row
        if (g_currentGame == GameId::FNR) {
            int dropRow = -1;
            for (int r = 5; r >= 0; --r) {
                if (g_game->get_board().get_cell(r, col) == ' ') {
                    dropRow = r;
                    break;
                }
            }
            if (dropRow == -1) {
                SetStatus("Column is full! Choose another column.", StatusTone::WARN);
                return;
            }
            row = dropRow;
        }

        char moveSym = g_game->get_current_player().get_symbol();
        if (g_currentGame == GameId::NUMERICAL) {
            moveSym = static_cast<char>('0' + g_selectedDigit);
        } else if (g_currentGame == GameId::WORD) {
            moveSym = g_selectedLetter;
        }

        std::vector<std::vector<char>> prevMatrix;
        if (g_currentGame == GameId::SUS) {
            prevMatrix = g_game->get_board().get_board_matrix();
        }

        if (g_game->submit_move(bgf::Move<char>(row, col, moveSym))) {
            if (g_currentGame == GameId::SUS) {
                UpdateSUSScoreFromDiff(prevMatrix, g_game->get_board().get_board_matrix());
            }
            UpdateScreen(hwnd);
            UpdateWindow(hwnd);
            MaybeScheduleAI(hwnd);
        } else if (g_game->get_status() == bgf::GameStatus::IN_PROGRESS) {
            if (g_currentGame == GameId::NUMERICAL) {
                SetStatus("Invalid move! Pick an empty cell and an unused digit of this turn's parity.",
                          StatusTone::WARN);
            } else {
                SetStatus("Cell already taken! Try another square.", StatusTone::WARN);
            }
        }
    }

    void HandleCharShortcut(HWND hwnd, char ch) {
        if (!g_game || g_game->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_currentGame == GameId::NUMERICAL && ch >= '1' && ch <= '9') {
            int d = ch - '0';
            if (((d % 2 == 1) == IsNumericalOddTurn()) && !IsDigitUsed(d)) {
                g_selectedDigit = d;
                UpdateScreen(hwnd);
            }
        } else if (g_currentGame == GameId::WORD && std::isalpha(static_cast<unsigned char>(ch))) {
            g_selectedLetter = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            UpdateScreen(hwnd);
        }
    }

    // ==================== Owner-Draw Rendering ====================

    void FillRoundRect(HDC hdc, const RECT& rc, int radius, COLORREF fillCol, COLORREF borderCol, int penW = 1) {
        HBRUSH br = CreateSolidBrush(fillCol);
        HPEN pen = CreatePen(PS_SOLID, penW, borderCol);
        HGDIOBJ oldBr = SelectObject(hdc, br);
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
        SelectObject(hdc, oldBr);
        SelectObject(hdc, oldPen);
        DeleteObject(br);
        DeleteObject(pen);
    }

    void DrawGameMenuButton(DRAWITEMSTRUCT* dis, int gameIdx) {
        HDC hdc = dis->hDC;
        RECT rc = dis->rcItem;
        bool active = (static_cast<int>(g_currentGame) == gameIdx);
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;

        COLORREF bg = active ? COL_ACCENT : (pressed ? COL_SIDEBAR_HI : COL_SIDEBAR);
        FillRoundRect(hdc, rc, 8, bg, bg, 1);

        if (active) {
            RECT bar = { rc.left + 3, rc.top + 6, rc.left + 7, rc.bottom - 6 };
            FillRoundRect(hdc, bar, 3, COL_ACCENT_LT, COL_ACCENT_LT, 1);
        }

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, active ? RGB(255, 255, 255) : COL_TEXT_LIGHT);
        SelectObject(hdc, active ? g_fontUIBold : g_fontUI);

        RECT textRc = { rc.left + 14, rc.top, rc.right - 6, rc.bottom };
        DrawTextA(hdc, GAME_SPECS[gameIdx].menuLabel, -1, &textRc,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    void DrawStartButton(DRAWITEMSTRUCT* dis) {
        HDC hdc = dis->hDC;
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        COLORREF bg = pressed ? COL_ACCENT_DK : COL_ACCENT;
        FillRoundRect(hdc, dis->rcItem, 10, bg, bg, 1);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        SelectObject(hdc, g_fontUIBold);
        DrawTextA(hdc, "New Game / Start", -1, &dis->rcItem,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    void DrawDigitButton(DRAWITEMSTRUCT* dis, int digit) {
        HDC hdc = dis->hDC;
        bool isOver = !g_game || (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);
        bool rightParity = ((digit % 2 == 1) == IsNumericalOddTurn());
        bool used = IsDigitUsed(digit);
        bool enabled = !isOver && rightParity && !used;
        bool selected = enabled && (g_selectedDigit == digit);
        bool isOdd = (digit % 2 == 1);

        COLORREF bg = RGB(255, 255, 255);
        COLORREF bdr = isOdd ? COL_P1_BORDER : COL_P2_BORDER;
        COLORREF txt = isOdd ? COL_P1_TEXT : COL_P2_TEXT;

        if (!enabled) {
            bg = RGB(226, 232, 240);
            bdr = RGB(203, 213, 225);
            txt = RGB(148, 163, 184);
        } else if (selected) {
            bg = isOdd ? COL_ACCENT : COL_P2_TEXT;
            bdr = bg;
            txt = RGB(255, 255, 255);
        }

        FillRoundRect(hdc, dis->rcItem, 8, bg, bdr, selected ? 2 : 1);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, txt);
        SelectObject(hdc, g_fontUIBold);
        char label[2] = { static_cast<char>('0' + digit), '\0' };
        DrawTextA(hdc, label, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    void DrawLetterButton(DRAWITEMSTRUCT* dis, int idx) {
        HDC hdc = dis->hDC;
        char ch = static_cast<char>('A' + idx);
        bool isOver = !g_game || (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);
        bool selected = !isOver && (g_selectedLetter == ch);

        COLORREF bg = isOver ? RGB(226, 232, 240) : (selected ? COL_WORD_TEXT : RGB(255, 255, 255));
        COLORREF bdr = isOver ? COL_BORDER : (selected ? COL_WORD_TEXT : COL_WORD_BDR);
        COLORREF txt = isOver ? RGB(148, 163, 184) : (selected ? RGB(255, 255, 255) : COL_WORD_TEXT);

        FillRoundRect(hdc, dis->rcItem, 6, bg, bdr, 1);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, txt);
        SelectObject(hdc, g_fontSmall);
        char label[2] = { ch, '\0' };
        DrawTextA(hdc, label, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    void DrawCellButton(DRAWITEMSTRUCT* dis, int row, int col) {
        HDC hdc = dis->hDC;
        RECT rc = dis->rcItem;
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;

        char ch = ' ';
        bool isOver = true;
        if (g_game) {
            isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);
            ch = g_game->get_board().get_cell(row, col);
        }

        // Memory X-O hides occupied marks until the game finishes
        bool hiddenMark = (g_currentGame == GameId::MEMORY && !isOver && ch != ' ');
        if (hiddenMark) ch = '?';

        // Special circular slot styling for Connect Four (FNR)
        if (g_currentGame == GameId::FNR) {
            HBRUSH frameBr = CreateSolidBrush(COL_FNR_FRAME);
            FillRect(hdc, &rc, frameBr);
            DeleteObject(frameBr);

            COLORREF discCol = RGB(255, 255, 255);
            if (ch == 'X') discCol = COL_FNR_P1;
            else if (ch == 'O') discCol = COL_FNR_P2;
            else if (pressed) discCol = RGB(219, 234, 254);

            HBRUSH dBr = CreateSolidBrush(discCol);
            HPEN dPen = CreatePen(PS_SOLID, 2, RGB(23, 37, 84));
            HGDIOBJ oldBr = SelectObject(hdc, dBr);
            HGDIOBJ oldPen = SelectObject(hdc, dPen);
            Ellipse(hdc, rc.left + 4, rc.top + 4, rc.right - 4, rc.bottom - 4);
            SelectObject(hdc, oldBr);
            SelectObject(hdc, oldPen);
            DeleteObject(dBr);
            DeleteObject(dPen);

            if (ch != ' ') {
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(255, 255, 255));
                SelectObject(hdc, g_fontCellSmall);
                char label[2] = { ch, '\0' };
                DrawTextA(hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            return;
        }

        COLORREF bg = pressed ? RGB(226, 232, 240) : RGB(255, 255, 255);
        COLORREF bdr = COL_BORDER;
        COLORREF txt = COL_TEXT_DARK;

        if (hiddenMark) {
            bg = COL_MEM_BG; bdr = COL_MEM_BDR; txt = COL_MEM_TEXT;
        } else if (ch == '#') {
            bg = COL_OBS_BG; bdr = RGB(30, 41, 59); txt = COL_OBS_TEXT;
        } else if (g_currentGame == GameId::WORD && ch != ' ') {
            bg = COL_WORD_BG; bdr = COL_WORD_BDR; txt = COL_WORD_TEXT;
        } else if (ch == 'X' || ch == 'S' || ch == '1' || ch == '3' || ch == '5' || ch == '7' || ch == '9') {
            bg = COL_P1_BG; bdr = COL_P1_BORDER; txt = COL_P1_TEXT;
        } else if (ch == 'O' || ch == 'U' || ch == '2' || ch == '4' || ch == '6' || ch == '8') {
            bg = COL_P2_BG; bdr = COL_P2_BORDER; txt = COL_P2_TEXT;
        }

        FillRoundRect(hdc, rc, 10, bg, bdr, (ch == ' ') ? 1 : 2);

        if (ch != ' ') {
            const GameSpec& spec = CurrentSpec();
            HFONT f = (spec.cellSize >= 110) ? g_fontCellBig :
                      (spec.cellSize >= 90)  ? g_fontCellMed : g_fontCellSmall;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, txt);
            SelectObject(hdc, f);
            char label[2] = { ch, '\0' };
            DrawTextA(hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    // ==================== Main Window Painting ====================

    void PaintWindow(HWND hwnd) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Background regions
        RECT sidebarRc = { 0, 0, SIDEBAR_W, CLIENT_H };
        FillRect(hdc, &sidebarRc, g_brSidebar);

        RECT canvasRc = { SIDEBAR_W, 0, CLIENT_W, CLIENT_H };
        FillRect(hdc, &canvasRc, g_brCanvas);

        SetBkMode(hdc, TRANSPARENT);

        // Sidebar brand header
        SetTextColor(hdc, RGB(255, 255, 255));
        SelectObject(hdc, g_fontTitle);
        RECT brandTitleRc = { 18, 12, SIDEBAR_W - 12, 40 };
        DrawTextA(hdc, "FCAI Board Games", -1, &brandTitleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, COL_TEXT_SUB);
        SelectObject(hdc, g_fontSmall);
        RECT brandSubRc = { 18, 39, SIDEBAR_W - 12, 58 };
        DrawTextA(hdc, "CS213 OOP Suite  •  Win32 GUI", -1, &brandSubRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // Sidebar divider lines
        HPEN divPen = CreatePen(PS_SOLID, 1, RGB(45, 58, 92));
        HGDIOBJ oldPen = SelectObject(hdc, divPen);
        MoveToEx(hdc, 16, 66, nullptr);
        LineTo(hdc, SIDEBAR_W - 16, 66);
        MoveToEx(hdc, 16, 505, nullptr);
        LineTo(hdc, SIDEBAR_W - 16, 505);
        SelectObject(hdc, oldPen);
        DeleteObject(divPen);

        // Sidebar Player Setup labels
        const GameSpec& spec = CurrentSpec();
        SetTextColor(hdc, COL_TEXT_SUB);
        SelectObject(hdc, g_fontSection);
        RECT secRc = { 16, 512, SIDEBAR_W - 16, 528 };
        DrawTextA(hdc, "PLAYER SETUP", -1, &secRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, COL_TEXT_LIGHT);
        SelectObject(hdc, g_fontSmall);
        RECT p1LblRc = { 16, 535, 70, 558 };
        RECT p2LblRc = { 16, 569, 70, 592 };
        DrawTextA(hdc, spec.p1Label, -1, &p1LblRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        DrawTextA(hdc, spec.p2Label, -1, &p2LblRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // AI availability caption under Start button
        SetTextColor(hdc, spec.hasSmartAI ? RGB(134, 239, 172) : COL_TEXT_SUB);
        SelectObject(hdc, g_fontSmall);
        RECT aiCapRc = { 16, 648, SIDEBAR_W - 16, 668 };
        DrawTextA(hdc, spec.hasSmartAI ? "Smart AI: Available for this game"
                                       : "Players: Human & Random Bot",
                  -1, &aiCapRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // Header card on right canvas
        RECT headerCard = { 300, 16, 920, 82 };
        FillRoundRect(hdc, headerCard, 12, COL_CARD, RGB(226, 232, 240), 1);

        SetTextColor(hdc, COL_TEXT_DARK);
        SelectObject(hdc, g_fontTitle);
        RECT titleRc = { 318, 23, 904, 50 };
        DrawTextA(hdc, spec.title, -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, COL_TEXT_MUTED);
        SelectObject(hdc, g_fontSubtitle);
        RECT rulesRc = { 318, 50, 904, 74 };
        DrawTextA(hdc, spec.rules, -1, &rulesRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // Status banner
        COLORREF sBg = RGB(219, 234, 254), sBdr = RGB(147, 197, 253), sTxt = RGB(30, 64, 175);
        switch (g_statusTone) {
        case StatusTone::P2:   sBg = RGB(255, 228, 230); sBdr = RGB(253, 164, 175); sTxt = RGB(159, 18, 57); break;
        case StatusTone::WIN:  sBg = RGB(209, 250, 229); sBdr = RGB(110, 231, 183); sTxt = RGB(6, 95, 70); break;
        case StatusTone::DRAW: sBg = RGB(226, 232, 240); sBdr = RGB(203, 213, 225); sTxt = RGB(51, 65, 85); break;
        case StatusTone::WARN: sBg = RGB(254, 243, 199); sBdr = RGB(252, 211, 77);  sTxt = RGB(146, 64, 14); break;
        default: break;
        }
        FillRoundRect(hdc, g_statusRect, 10, sBg, sBdr, 1);
        SetTextColor(hdc, sTxt);
        SelectObject(hdc, g_fontUIBold);
        DrawTextA(hdc, g_statusText.c_str(), -1, &g_statusRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // Connect Four blue frame behind the 6x7 grid
        if (g_drawFnrFrame) {
            FillRoundRect(hdc, g_boardFrameRect, 14, COL_FNR_FRAME, RGB(23, 37, 84), 2);
        }

        // Bottom tray label / footer hint
        if (g_currentGame == GameId::NUMERICAL) {
            SetTextColor(hdc, COL_TEXT_MUTED);
            SelectObject(hdc, g_fontSmall);
            RECT digLbl = { 300, 604, 920, 622 };
            DrawTextA(hdc, "Pick an unused number (Odd on P1 turn, Even on P2 turn) — or press keys 1-9:",
                      -1, &digLbl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else if (spec.footerHint[0] != '\0') {
            SetTextColor(hdc, COL_TEXT_MUTED);
            SelectObject(hdc, g_fontSubtitle);
            RECT footRc = { 300, 616, 920, 648 };
            DrawTextA(hdc, spec.footerHint, -1, &footRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        EndPaint(hwnd, &ps);
    }

    // ==================== Window Procedure ====================

    LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_CREATE) {
            g_mainHwnd = hwnd;

            // Fonts
            g_fontTitle     = CreateFontA(21, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontSubtitle  = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontSection   = CreateFontA(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontUI        = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontUIBold    = CreateFontA(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontSmall     = CreateFontA(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontCellBig   = CreateFontA(52, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontCellMed   = CreateFontA(38, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
            g_fontCellSmall = CreateFontA(25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");

            // Brushes
            g_brSidebar = CreateSolidBrush(COL_SIDEBAR);
            g_brCanvas  = CreateSolidBrush(COL_CANVAS);
            g_brCard    = CreateSolidBrush(COL_CARD);

            // Sidebar game buttons
            for (int i = 0; i < NUM_GAMES; ++i) {
                g_gameBtns[i] = CreateWindowA("BUTTON", GAME_SPECS[i].menuLabel,
                    WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                    12, 78 + i * 35, SIDEBAR_W - 24, 32,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GAME_BASE + i)), nullptr, nullptr);
            }

            // Player setup controls
            g_p1NameEdit = CreateWindowA("EDIT", "Player X",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                72, 534, 90, 24, hwnd, reinterpret_cast<HMENU>(ID_P1_NAME), nullptr, nullptr);
            SendMessageA(g_p1NameEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);

            g_p1TypeCombo = CreateWindowA("COMBOBOX", "",
                WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                168, 534, 96, 120, hwnd, reinterpret_cast<HMENU>(ID_P1_TYPE), nullptr, nullptr);
            SendMessageA(g_p1TypeCombo, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);

            g_p2NameEdit = CreateWindowA("EDIT", "Player O",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                72, 568, 90, 24, hwnd, reinterpret_cast<HMENU>(ID_P2_NAME), nullptr, nullptr);
            SendMessageA(g_p2NameEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);

            g_p2TypeCombo = CreateWindowA("COMBOBOX", "",
                WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                168, 568, 96, 120, hwnd, reinterpret_cast<HMENU>(ID_P2_TYPE), nullptr, nullptr);
            SendMessageA(g_p2TypeCombo, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);

            g_startBtn = CreateWindowA("BUTTON", "New Game / Start",
                WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                16, 606, SIDEBAR_W - 32, 38,
                hwnd, reinterpret_cast<HMENU>(ID_START_BTN), nullptr, nullptr);

            // Reusable 7x7 board cell button pool
            for (int r = 0; r < 7; ++r) {
                for (int c = 0; c < 7; ++c) {
                    int id = ID_CELL_BASE + r * 7 + c;
                    g_cellBtns[r][c] = CreateWindowA("BUTTON", "",
                        WS_CHILD | BS_OWNERDRAW,
                        0, 0, 50, 50,
                        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
                }
            }

            // Numerical digit buttons (1,3,5,7,9 | 2,4,6,8)
            int xCur = 379;
            for (int i = 0; i < 9; ++i) {
                int d = DIGIT_ORDER[i];
                if (i == 5) xCur += 18; // gap separating Odd and Even groups
                g_digitBtns[d] = CreateWindowA("BUTTON", "",
                    WS_CHILD | BS_OWNERDRAW,
                    xCur, 626, 44, 34,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DIGIT_BASE + d)), nullptr, nullptr);
                xCur += 50;
            }

            // Word letter buttons (A-M row 1, N-Z row 2)
            for (int i = 0; i < 26; ++i) {
                int row = i / 13;
                int col = i % 13;
                int x = 346 + col * 41;
                int y = 604 + row * 32;
                g_letterBtns[i] = CreateWindowA("BUTTON", "",
                    WS_CHILD | BS_OWNERDRAW,
                    x, y, 36, 27,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_LETTER_BASE + i)), nullptr, nullptr);
            }

            // Default startup: Classic X-O (Human vs Smart AI)
            PopulateTypeCombo(g_p1TypeCombo, true, 0);
            PopulateTypeCombo(g_p2TypeCombo, true, 2);
            SelectGame(hwnd, GameId::CLASSIC_XO);
            return 0;
        }

        if (msg == WM_DRAWITEM) {
            auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if (!dis) return FALSE;
            int id = static_cast<int>(dis->CtlID);

            if (id >= ID_GAME_BASE && id < ID_GAME_BASE + NUM_GAMES) {
                DrawGameMenuButton(dis, id - ID_GAME_BASE);
                return TRUE;
            }
            if (id == ID_START_BTN) {
                DrawStartButton(dis);
                return TRUE;
            }
            if (id >= ID_DIGIT_BASE + 1 && id <= ID_DIGIT_BASE + 9) {
                DrawDigitButton(dis, id - ID_DIGIT_BASE);
                return TRUE;
            }
            if (id >= ID_LETTER_BASE && id < ID_LETTER_BASE + 26) {
                DrawLetterButton(dis, id - ID_LETTER_BASE);
                return TRUE;
            }
            if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 49) {
                int idx = id - ID_CELL_BASE;
                DrawCellButton(dis, idx / 7, idx % 7);
                return TRUE;
            }
            return FALSE;
        }

        if (msg == WM_COMMAND) {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (code != BN_CLICKED) return 0;

            if (id >= ID_GAME_BASE && id < ID_GAME_BASE + NUM_GAMES) {
                SelectGame(hwnd, static_cast<GameId>(id - ID_GAME_BASE));
                return 0;
            }
            if (id == ID_START_BTN) {
                StartGame(hwnd);
                return 0;
            }
            if (id >= ID_DIGIT_BASE + 1 && id <= ID_DIGIT_BASE + 9) {
                int d = id - ID_DIGIT_BASE;
                if (g_currentGame == GameId::NUMERICAL &&
                    ((d % 2 == 1) == IsNumericalOddTurn()) && !IsDigitUsed(d)) {
                    g_selectedDigit = d;
                    UpdateScreen(hwnd);
                }
                return 0;
            }
            if (id >= ID_LETTER_BASE && id < ID_LETTER_BASE + 26) {
                g_selectedLetter = static_cast<char>('A' + (id - ID_LETTER_BASE));
                UpdateScreen(hwnd);
                return 0;
            }
            if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 49) {
                int idx = id - ID_CELL_BASE;
                HandleCellClick(hwnd, idx / 7, idx % 7);
                return 0;
            }
            return 0;
        }

        if (msg == WM_TIMER && wParam == TIMER_AI) {
            KillTimer(hwnd, TIMER_AI);
            if (!g_game || g_game->get_status() != bgf::GameStatus::IN_PROGRESS) return 0;
            if (g_game->get_current_player().get_type() == bgf::PlayerType::HUMAN) return 0;

            std::vector<std::vector<char>> prevMatrix;
            if (g_currentGame == GameId::SUS) {
                prevMatrix = g_game->get_board().get_board_matrix();
            }

            g_aiBusy = true;
            bool moved = g_game->step_ai();
            g_aiBusy = false;

            if (moved && g_currentGame == GameId::SUS) {
                UpdateSUSScoreFromDiff(prevMatrix, g_game->get_board().get_board_matrix());
            }

            UpdateScreen(hwnd);
            UpdateWindow(hwnd);
            if (moved) {
                MaybeScheduleAI(hwnd);
            }
            return 0;
        }

        if (msg == WM_PAINT) {
            PaintWindow(hwnd);
            return 0;
        }

        if (msg == WM_ERASEBKGND) {
            return 1; // PaintWindow fills the entire client area (reduces flicker)
        }

        if (msg == WM_DESTROY) {
            KillTimer(hwnd, TIMER_AI);
            DeleteObject(g_fontTitle);
            DeleteObject(g_fontSubtitle);
            DeleteObject(g_fontSection);
            DeleteObject(g_fontUI);
            DeleteObject(g_fontUIBold);
            DeleteObject(g_fontSmall);
            DeleteObject(g_fontCellBig);
            DeleteObject(g_fontCellMed);
            DeleteObject(g_fontCellSmall);
            DeleteObject(g_brSidebar);
            DeleteObject(g_brCanvas);
            DeleteObject(g_brCard);
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    std::srand(static_cast<unsigned>(std::time(nullptr))); // seeds WordTicTacToeBoard::get_valid_moves

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesGUI";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    RegisterClassA(&wc);

    DWORD style = (WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN;
    RECT rc = { 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowA("FCAIBoardGamesGUI", "FCAI Board Games — CS213 GUI",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        if (msg.message == WM_CHAR && msg.hwnd != g_p1NameEdit && msg.hwnd != g_p2NameEdit) {
            HandleCharShortcut(hwnd, static_cast<char>(msg.wParam));
        }
        DispatchMessageA(&msg);
    }
    return 0;
}