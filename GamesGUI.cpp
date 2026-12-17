// ============================================================================
// GamesGUI.cpp - ONE Win32 window that runs all the team's games.
//
// Rules followed (Task 6): BoardGame_Framework.h and every game class are used
// exactly as they are. The GUI only talks to bgf::GameEngine through
// submit_move() and step_ai(); there is no game logic in this file.
//
// Build: this file REPLACES main.cpp (it has WinMain). Do NOT add 4UI.cpp or
// MemoryUI.cpp (they are separate GUI programs with their own WinMain).
// ============================================================================
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS.h"
#include "FNR.h"
#include "FiveByFiveGame.h"
#include "WordTicTacToe.h"
#include "MiserGame.h"
#include "DiamondGame.h"
#include "4Board.h"
#include "4AI.h"
#include "Pyramidboard.h"
#include "PyramidAI.h"
#include "NumericalBoard.h"
#include "MemoryBoard.h"
#include "ObstacleBoard.h"

using BoardPtr  = std::shared_ptr<bgf::Board<char>>;
using PlayerPtr = std::shared_ptr<bgf::Player<char>>;

// ---------------------------------------------------------------------------
// Per-game description. Everything that differs between games is data here,
// so one generic board view can show any of them.
// ---------------------------------------------------------------------------
enum Picker { P_NONE, P_NUMBER, P_LETTER };   // extra input some games need

struct GameDef {
    const char* title;
    int  rows, cols;
    char sym1, sym2;                 // symbols the two players carry
    const char* name1;
    const char* name2;
    Picker picker;                   // Numerical: number, Word: letter
    bool gravity;                    // Four-in-a-row: click a column, piece falls
    bool hideMarks;                  // Memory: show '?' instead of the mark
    bool (*visible)(int, int);       // nullptr = every cell is part of the board
    std::function<BoardPtr()> makeBoard;
    std::function<PlayerPtr(const std::string&, char)> makeSmart;  // empty = none
};

template <class B> BoardPtr  mk()  { return std::make_shared<B>(); }
template <class P> PlayerPtr mkp(const std::string& n, char s) { return std::make_shared<P>(n, s); }

static bool PyramidCell(int r, int c) {
    return (r == 0 && c == 2) || (r == 1 && c >= 1 && c <= 3) || r == 2;
}
static bool DiamondCell(int r, int c) {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

static std::vector<GameDef> g_defs;

static void BuildGames() {
    g_defs = {
        { "X-O (3x3)",            3, 3, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, nullptr,     mk<XOBoard>,              mkp<XOMinimaxPlayer> },
        { "SUS (3x3)",            3, 3, 'S', 'U', "Player S", "Player U", P_NONE,   false, false, nullptr,     mk<bgf::SUSBoard>,        mkp<bgf::SUSMinimaxPlayer> },
        { "Four-in-a-row (6x7)",  6, 7, 'X', 'O', "Player X", "Player O", P_NONE,   true,  false, nullptr,     mk<bgf::FNRBoard>,        mkp<bgf::FNRMinimaxPlayer> },
        { "5x5 X-O",              5, 5, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, nullptr,     mk<FiveByFiveBoard>,      nullptr },
        { "Word X-O (3x3)",       3, 3, 'A', 'A', "Player 1", "Player 2", P_LETTER, false, false, nullptr,     mk<WordTicTacToeBoard>,   nullptr },
        { "Misere X-O (3x3)",     3, 3, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, nullptr,     mk<MiserBoard>,           mkp<MiserMinimaxPlayer> },
        { "Diamond X-O",          7, 7, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, DiamondCell, mk<DiamondBoard>,         mkp<DiamondMinimaxPlayer> },
        { "4x4 X-O",              4, 4, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, nullptr,     mk<bgf::FourInARowBoard>, mkp<bgf::FourSmartPlayer> },
        { "Pyramid X-O",          3, 5, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, PyramidCell, mk<bgf::PyramidBoard>,    mkp<bgf::SmartPlayer> },
        { "Numerical X-O (3x3)",  3, 3, '\x01', '\x02', "Player 1 (Odd)", "Player 2 (Even)", P_NUMBER, false, false, nullptr, mk<bgf::NumericalBoard>, nullptr },
        { "Memory X-O (3x3)",     3, 3, 'X', 'O', "Player X", "Player O", P_NONE,   false, true,  nullptr,     mk<bgf::MemoryBoard>,     nullptr },
        { "Obstacles X-O (6x6)",  6, 6, 'X', 'O', "Player X", "Player O", P_NONE,   false, false, nullptr,     mk<bgf::ObstacleBoard>,   nullptr },
    };
}

// ---------------------------------------------------------------------------
// Window state
// ---------------------------------------------------------------------------
constexpr int MAXR = 7, MAXC = 7;                       // biggest board (Diamond)
constexpr int CLIENT_W = 490, CLIENT_H = 590;
constexpr int GRID_PX = 462, GRID_Y = 112;
enum { ID_GAME = 1, ID_MODE = 2, ID_NEW = 3, ID_PICK = 4, ID_CELL0 = 100 };

static HWND  g_cells[MAXR][MAXC];
static HWND  g_gameBox, g_modeBox, g_pickLabel, g_pickBox, g_status;
static HFONT g_cellFont = nullptr;
static int   g_cur = 0;                                 // selected game index
static std::unique_ptr<bgf::GameEngine<char>> g_game;
static bool  g_announced = false;                       // "Game Over" box shown once
static bool  g_dicFound = false, g_dicWarned = false;

static void SetStatus(const std::string& s) { SetWindowTextA(g_status, s.c_str()); }

// ---------------------------------------------------------------------------
// dic.txt fix: WordTicTacToeBoard opens "dic.txt" relative to the working
// directory. Look for it beside the .exe and up to 4 parent folders (this
// covers CLion's cmake-build-debug folder), then make that the working dir.
// ---------------------------------------------------------------------------
static void FindDictionary() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir(path, n);
    for (int up = 0; up < 5; ++up) {
        size_t cut = dir.find_last_of("\\/");
        if (cut == std::string::npos) break;
        dir = dir.substr(0, cut);             // 1st pass strips the .exe name
        if (GetFileAttributesA((dir + "\\dic.txt").c_str()) != INVALID_FILE_ATTRIBUTES) {
            SetCurrentDirectoryA(dir.c_str());
            g_dicFound = true;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Layout: place/show/hide the 7x7 pool of buttons to fit the selected game
// ---------------------------------------------------------------------------
static void LayoutGrid() {
    const GameDef& d = g_defs[g_cur];
    int cell = std::min(120, GRID_PX / std::max(d.rows, d.cols));
    int x0 = (CLIENT_W - d.cols * cell) / 2;

    HFONT font = CreateFontA(cell / 2, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    for (int r = 0; r < MAXR; ++r) {
        for (int c = 0; c < MAXC; ++c) {
            HWND h = g_cells[r][c];
            SendMessageA(h, WM_SETFONT, (WPARAM)font, TRUE);
            bool used = r < d.rows && c < d.cols && (!d.visible || d.visible(r, c));
            if (used) {
                MoveWindow(h, x0 + c * cell, GRID_Y + r * cell, cell - 4, cell - 4, TRUE);
                SetWindowTextA(h, " ");
                ShowWindow(h, SW_SHOW);
            } else {
                ShowWindow(h, SW_HIDE);
            }
        }
    }
    if (g_cellFont) DeleteObject(g_cellFont);
    g_cellFont = font;
}

// Show the picker only for games that need it (letter list is fixed A-Z)
static void SetupPicker() {
    const GameDef& d = g_defs[g_cur];
    int show = (d.picker == P_NONE) ? SW_HIDE : SW_SHOW;
    ShowWindow(g_pickLabel, show);
    ShowWindow(g_pickBox, show);
    if (d.picker == P_LETTER) {
        SetWindowTextA(g_pickLabel, "Letter:");
        SendMessageA(g_pickBox, CB_RESETCONTENT, 0, 0);
        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            char s[2] = { ch, '\0' };
            SendMessageA(g_pickBox, CB_ADDSTRING, 0, (LPARAM)s);
        }
        SendMessageA(g_pickBox, CB_SETCURSEL, 0, 0);
    }
}

// Numerical: offer only numbers the current player may legally play
// (right parity, not already on the board).
static void RefreshNumberPicker() {
    bool odd = g_game->get_current_player().get_symbol() == 1;
    const auto& real = g_game->get_board().get_board_matrix();
    bool used[10] = {};
    for (const auto& row : real)
        for (char ch : row)
            if (ch >= '1' && ch <= '9') used[ch - '0'] = true;

    SetWindowTextA(g_pickLabel, "Number:");
    SendMessageA(g_pickBox, CB_RESETCONTENT, 0, 0);
    for (int n = 1; n <= 9; ++n) {
        if ((n % 2 == 1) == odd && !used[n]) {
            char s[2] = { char('0' + n), '\0' };
            SendMessageA(g_pickBox, CB_ADDSTRING, 0, (LPARAM)s);
        }
    }
    SendMessageA(g_pickBox, CB_SETCURSEL, 0, 0);
}

// ---------------------------------------------------------------------------
// Redraw everything from the framework's board
// ---------------------------------------------------------------------------
static void Refresh(HWND hwnd, const std::string& note) {
    const GameDef& d = g_defs[g_cur];
    const bgf::Board<char>& board = g_game->get_board();
    auto disp = board.get_display_matrix();
    const auto& real = board.get_board_matrix();
    bool over = g_game->get_status() != bgf::GameStatus::IN_PROGRESS;

    for (int r = 0; r < d.rows; ++r) {
        for (int c = 0; c < d.cols; ++c) {
            if (d.visible && !d.visible(r, c)) continue;
            char ch = disp[r][c];
            // Memory: the display matrix is blank, so use occupancy from the
            // real board; show '?' until the game ends, then reveal the marks.
            if (d.hideMarks && real[r][c] != ' ') ch = over ? real[r][c] : '?';
            char label[2] = { ch, '\0' };
            SetWindowTextA(g_cells[r][c], label);
        }
    }

    std::string msg;
    if (over) msg = g_game->get_status_message();
    else      msg = note + "Turn: " + g_game->get_current_player().get_name();

    // 5x5: show the running count of three-in-a-rows (count_threes is public)
    if (auto* five = dynamic_cast<const FiveByFiveBoard*>(&board))
        msg += "    [X: " + std::to_string(five->count_threes('X')) +
               "   O: " + std::to_string(five->count_threes('O')) + "]";

    SetStatus(msg);
    if (d.picker == P_NUMBER) RefreshNumberPicker();

    if (over && !g_announced) {
        g_announced = true;
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
}

// ---------------------------------------------------------------------------
// Start a new game with the selected board and opponent
// ---------------------------------------------------------------------------
static void StartGame(HWND hwnd) {
    const GameDef& d = g_defs[g_cur];
    int mode = (int)SendMessageA(g_modeBox, CB_GETCURSEL, 0, 0);   // 0=2 players 1=random 2=smart

    if (d.picker == P_LETTER && !g_dicFound && !g_dicWarned) {      // only Word X-O needs the dictionary
        g_dicWarned = true;
        MessageBoxA(hwnd,
            "dic.txt was not found next to the program or in its parent folders.\n"
            "Word X-O cannot detect any word without it.",
            "Dictionary missing", MB_OK | MB_ICONWARNING);
    }

    BoardPtr board = d.makeBoard();
    PlayerPtr p1 = std::make_shared<bgf::Player<char>>(d.name1, d.sym1, bgf::PlayerType::HUMAN);
    PlayerPtr p2;
    std::string note;

    if (mode == 0) {
        p2 = std::make_shared<bgf::Player<char>>(d.name2, d.sym2, bgf::PlayerType::HUMAN);
    } else if (mode == 2 && d.makeSmart) {
        p2 = d.makeSmart("Smart AI", d.sym2);
    } else {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Computer", d.sym2);
        if (mode == 2) note = "(no Smart AI for this game - using Random)  ";
    }

    g_game = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<PlayerPtr, 2>{ p1, p2 }, nullptr);   // nullptr UI: Windows draws the screen
    g_announced = false;

    LayoutGrid();
    SetupPicker();
    Refresh(hwnd, note);
}

// ---------------------------------------------------------------------------
// A board button was clicked
// ---------------------------------------------------------------------------
static void OnCell(HWND hwnd, int r, int c) {
    const GameDef& d = g_defs[g_cur];

    if (g_game->get_status() != bgf::GameStatus::IN_PROGRESS) {
        SetStatus("Game over - press New Game.");
        return;
    }
    if (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

    // Four-in-a-row: the click picks a column; find the lowest empty row in it
    if (d.gravity) {
        int row = -1;
        for (int i = d.rows - 1; i >= 0; --i)
            if (g_game->get_board().get_cell(i, c) == ' ') { row = i; break; }
        if (row < 0) { SetStatus("That column is full."); return; }
        r = row;
    }

    // The move's symbol is the player's symbol, except where the player chooses
    // what to place (Numerical: a number, Word: a letter).
    char sym = g_game->get_current_player().get_symbol();
    if (d.picker != P_NONE) {
        int sel = (int)SendMessageA(g_pickBox, CB_GETCURSEL, 0, 0);
        if (sel == CB_ERR) { SetStatus("Choose a value in the box first."); return; }
        char buf[8] = {};
        SendMessageA(g_pickBox, CB_GETLBTEXT, sel, (LPARAM)buf);
        sym = buf[0];
    }

    // 1. Human move through the framework (board rules decide if it is legal)
    if (!g_game->submit_move(bgf::Move<char>(r, c, sym))) {
        SetStatus("Invalid move - try another cell.");
        return;
    }
    Refresh(hwnd, "");

    // 2. If it is now the computer's turn, let the framework play it
    if (g_game->get_status() == bgf::GameStatus::IN_PROGRESS &&
        g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
        SetStatus("Computer is thinking...");
        RedrawWindow(hwnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
        HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
        bool ok = g_game->step_ai();
        SetCursor(old);
        Refresh(hwnd, "");
        if (!ok && g_game->get_status() == bgf::GameStatus::IN_PROGRESS)
            SetStatus("The computer could not find a move.");
    }
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------
static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HFONT ui = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        const DWORD combo = WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL;

        g_gameBox = CreateWindowA("COMBOBOX", "", combo, 12, 10, 220, 320,
            hwnd, (HMENU)(INT_PTR)ID_GAME, nullptr, nullptr);
        g_modeBox = CreateWindowA("COMBOBOX", "", combo, 240, 10, 130, 200,
            hwnd, (HMENU)(INT_PTR)ID_MODE, nullptr, nullptr);
        HWND newBtn = CreateWindowA("BUTTON", "New Game", WS_VISIBLE | WS_CHILD,
            378, 9, 100, 26, hwnd, (HMENU)(INT_PTR)ID_NEW, nullptr, nullptr);
        g_pickLabel = CreateWindowA("STATIC", "Number:", WS_CHILD,
            12, 48, 70, 20, hwnd, nullptr, nullptr, nullptr);
        g_pickBox = CreateWindowA("COMBOBOX", "", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            86, 44, 90, 220, hwnd, (HMENU)(INT_PTR)ID_PICK, nullptr, nullptr);
        g_status = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            12, 78, CLIENT_W - 24, 26, hwnd, nullptr, nullptr, nullptr);

        for (HWND h : { g_gameBox, g_modeBox, newBtn, g_pickLabel, g_pickBox, g_status })
            SendMessageA(h, WM_SETFONT, (WPARAM)ui, TRUE);

        for (const GameDef& d : g_defs)
            SendMessageA(g_gameBox, CB_ADDSTRING, 0, (LPARAM)d.title);
        SendMessageA(g_gameBox, CB_SETCURSEL, 0, 0);

        SendMessageA(g_modeBox, CB_ADDSTRING, 0, (LPARAM)"2 Players");
        SendMessageA(g_modeBox, CB_ADDSTRING, 0, (LPARAM)"Human vs Random");
        SendMessageA(g_modeBox, CB_ADDSTRING, 0, (LPARAM)"Human vs Smart AI");
        SendMessageA(g_modeBox, CB_SETCURSEL, 0, 0);

        for (int r = 0; r < MAXR; ++r)
            for (int c = 0; c < MAXC; ++c)
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD,
                    0, 0, 10, 10, hwnd,
                    (HMENU)(INT_PTR)(ID_CELL0 + r * MAXC + c), nullptr, nullptr);

        StartGame(hwnd);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam), note = HIWORD(wParam);
        if ((id == ID_GAME || id == ID_MODE) && note == CBN_SELCHANGE) {
            if (id == ID_GAME) g_cur = (int)SendMessageA(g_gameBox, CB_GETCURSEL, 0, 0);
            StartGame(hwnd);
        } else if (id == ID_NEW) {
            StartGame(hwnd);
        } else if (id >= ID_CELL0 && id < ID_CELL0 + MAXR * MAXC) {
            OnCell(hwnd, (id - ID_CELL0) / MAXC, (id - ID_CELL0) % MAXC);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_cellFont) DeleteObject(g_cellFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    std::srand((unsigned)std::time(nullptr));   // Word X-O's random letters use rand()
    FindDictionary();                           // make dic.txt reachable (see above)
    BuildGames();

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "BoardGamesWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowA("BoardGamesWindow", "FCAI Board Games", style,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInstance, nullptr);
    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
