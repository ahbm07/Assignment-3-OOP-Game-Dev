// ============================================================================
// GamesGUI.cpp - ONE modern-looking Win32 window that runs all the team's games.
//
// Rules followed (Task 6): BoardGame_Framework.h and every game class are used
// exactly as they are. The GUI only talks to bgf::GameEngine through
// submit_move() and step_ai(); there is no game logic in this file.
//
// Look: dark theme, game sidebar, rounded owner-drawn buttons, anti-aliased
// X / O marks drawn with GDI+ (built into Windows, no third-party library).
//
// Build: this file REPLACES main.cpp (it has WinMain) and needs the gdiplus
// library:  target_link_libraries(BoardGamesGUI gdiplus)
// ============================================================================
#define NOMINMAX
#include <windows.h>
#include <algorithm>
using std::min;     // the GDI+ headers call min/max unqualified
using std::max;
#include <gdiplus.h>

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

namespace gp = Gdiplus;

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
    bool gravity;                    // Four-in-a-row: click a column, disc falls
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
// Layout constants and window state
// ---------------------------------------------------------------------------
constexpr int MAXR = 7, MAXC = 7;                       // biggest board (Diamond)
constexpr int CLIENT_W = 780, CLIENT_H = 640;
constexpr int SIDE_W = 220;                             // sidebar width
constexpr int MX = 244, MW = 516;                       // main area x and width
constexpr int GRID_PX = 480;                            // max grid size in pixels

// control ids
enum { ID_NEW = 3, ID_CELL0 = 100, ID_GAME0 = 200, ID_MODE0 = 300, ID_CHIP0 = 400 };

static HWND  g_hwnd = nullptr;
static HWND  g_cells[MAXR][MAXC];
static HWND  g_sideBtn[16];
static HWND  g_modeBtn[3];
static HWND  g_chips[26];
static HWND  g_hover = nullptr;                         // button under the mouse
static WNDPROC g_oldBtnProc = nullptr;

static int   g_cur = 0;                                 // selected game index
static int   g_mode = 0;                                // 0=2 players 1=random 2=smart
static std::unique_ptr<bgf::GameEngine<char>> g_game;
static bool  g_dicFound = false, g_dicWarned = false;

static char  g_shown[MAXR][MAXC];                       // what each cell displays
static std::vector<std::vector<char>> g_prev;           // previous real board
static int   g_lastR = -1, g_lastC = -1;                // last move (highlighted)
static bool  g_over = false;
static char  g_pickSel = 0;                             // selected number/letter
static bool  g_chipOn[26];                              // which chips are playable

static std::string g_statusText;
static int   g_statusKind = 0;                          // 0 playing, 1 win, 2 draw
static RECT  g_statusRc = { MX, 70, MX + MW, 110 };

// ---------------------------------------------------------------------------
// Colour palette (dark theme)
// ---------------------------------------------------------------------------
static gp::Color C(int r, int g, int b, int a = 255) {
    return gp::Color((BYTE)a, (BYTE)r, (BYTE)g, (BYTE)b);
}
static const gp::Color BG        = C(20, 22, 33);
static const gp::Color SIDE      = C(27, 30, 45);
static const gp::Color CARD      = C(38, 42, 62);
static const gp::Color CARD_HOT  = C(52, 57, 84);
static const gp::Color HOLE      = C(20, 22, 33);
static const gp::Color ACCENT    = C(99, 102, 241);
static const gp::Color ACCENT_HI = C(124, 128, 255);
static const gp::Color TEXT      = C(232, 236, 245);
static const gp::Color MUTED     = C(140, 148, 170);
static const gp::Color DIM       = C(80, 85, 110);
static const gp::Color GOOD      = C(16, 160, 120);
static const gp::Color GOOD_HI   = C(30, 190, 145);
static const gp::Color AMBER     = C(190, 135, 25);
static const gp::Color WHITE     = C(255, 255, 255);
static const gp::Color X_COL     = C(96, 165, 250);
static const gp::Color O_COL     = C(251, 146, 60);
static const gp::Color S_COL     = C(52, 211, 153);
static const gp::Color U_COL     = C(244, 114, 182);
static const gp::Color ODD_COL   = C(34, 211, 238);
static const gp::Color EVEN_COL  = C(250, 204, 21);
static const gp::Color LETTER_COL= C(196, 181, 253);

static gp::Color g_dotColor = X_COL;                    // colour of "whose turn" dot

static gp::Color WithAlpha(const gp::Color& c, int a) {
    return gp::Color((BYTE)a, c.GetR(), c.GetG(), c.GetB());
}

// colour used for a mark, depending on the game
static gp::Color MarkColor(char ch, const GameDef& d) {
    if (d.picker == P_LETTER) return LETTER_COL;
    switch (ch) {
    case 'X': return X_COL;
    case 'O': return O_COL;
    case 'S': return S_COL;
    case 'U': return U_COL;
    }
    if (ch >= '1' && ch <= '9') return ((ch - '0') % 2) ? ODD_COL : EVEN_COL;
    return MUTED;
}

// ---------------------------------------------------------------------------
// Small GDI+ drawing helpers
// ---------------------------------------------------------------------------
static std::wstring W(const std::string& s) { return std::wstring(s.begin(), s.end()); }

static void RoundPath(gp::GraphicsPath& p, gp::RectF r, float rad) {
    float d = rad * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    p.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    p.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    p.CloseFigure();
}
static void FillRound(gp::Graphics& g, gp::RectF r, float rad, const gp::Color& c) {
    gp::GraphicsPath p; RoundPath(p, r, rad);
    gp::SolidBrush b(c); g.FillPath(&b, &p);
}
static void StrokeRound(gp::Graphics& g, gp::RectF r, float rad, const gp::Color& c, float w) {
    gp::GraphicsPath p; RoundPath(p, r, rad);
    gp::Pen pen(c, w); g.DrawPath(&pen, &p);
}
static void FillBox(gp::Graphics& g, float w, float h, const gp::Color& c) {
    gp::SolidBrush b(c); g.FillRectangle(&b, 0.0f, 0.0f, w, h);
}
static void Txt(gp::Graphics& g, const std::wstring& s, gp::RectF r, float px,
                const gp::Color& col, bool bold,
                gp::StringAlignment horiz = gp::StringAlignmentCenter) {
    gp::FontFamily fam(L"Segoe UI");
    gp::Font font(&fam, px, bold ? gp::FontStyleBold : gp::FontStyleRegular, gp::UnitPixel);
    gp::StringFormat sf;
    sf.SetAlignment(horiz);
    sf.SetLineAlignment(gp::StringAlignmentCenter);
    sf.SetFormatFlags(gp::StringFormatFlagsNoWrap);
    gp::SolidBrush b(col);
    g.DrawString(s.c_str(), -1, &font, r, &sf, &b);
}

// Draw one mark inside rectangle r: shapes for X / O, discs for Four-in-a-row,
// coloured text for everything else (S, U, digits, letters, '?').
static void DrawMark(gp::Graphics& g, gp::RectF r, char ch, const gp::Color& col, const GameDef& d) {
    float side = std::min(r.Width, r.Height);
    if (d.gravity) {
        float in = side * 0.14f;
        gp::SolidBrush b(col);
        g.FillEllipse(&b, r.X + in, r.Y + in, r.Width - 2 * in, r.Height - 2 * in);
    } else if (d.picker == P_NONE && ch == 'X') {
        float in = side * 0.28f;
        gp::Pen pen(col, side * 0.11f);
        pen.SetStartCap(gp::LineCapRound); pen.SetEndCap(gp::LineCapRound);
        g.DrawLine(&pen, r.X + in, r.Y + in, r.X + r.Width - in, r.Y + r.Height - in);
        g.DrawLine(&pen, r.X + r.Width - in, r.Y + in, r.X + in, r.Y + r.Height - in);
    } else if (d.picker == P_NONE && ch == 'O') {
        float in = side * 0.25f;
        gp::Pen pen(col, side * 0.11f);
        g.DrawEllipse(&pen, r.X + in, r.Y + in, r.Width - 2 * in, r.Height - 2 * in);
    } else {
        Txt(g, std::wstring(1, (wchar_t)ch), r, side * 0.55f, col, true);
    }
}

// ---------------------------------------------------------------------------
// Owner-draw: each kind of button
// ---------------------------------------------------------------------------
static void DrawCell(gp::Graphics& g, int id, float w, float h, bool hover, bool pressed) {
    const GameDef& d = g_defs[g_cur];
    int idx = id - ID_CELL0, r = idx / MAXC, c = idx % MAXC;
    char ch = g_shown[r][c];
    bool humanTurn = g_game && !g_over &&
        g_game->get_current_player().get_type() == bgf::PlayerType::HUMAN;

    FillBox(g, w, h, BG);
    gp::RectF cell(2, 2, w - 4, h - 4);
    float rad = std::min(w, h) * 0.16f;

    // Four-in-a-row: highlight the whole column under the mouse
    int hid = g_hover ? GetDlgCtrlID(g_hover) : 0;
    bool hoverCol = d.gravity && humanTurn && hid >= ID_CELL0 &&
                    hid < ID_CELL0 + MAXR * MAXC && ((hid - ID_CELL0) % MAXC) == c;

    gp::Color base = CARD;
    if ((hover && ch == ' ' && humanTurn) || hoverCol) base = CARD_HOT;
    if (pressed && ch == ' ' && humanTurn) base = C(70, 76, 112);
    FillRound(g, cell, rad, base);

    if (ch == '#') {                                    // obstacle block
        float in = std::min(w, h) * 0.24f;
        FillRound(g, gp::RectF(cell.X + in, cell.Y + in, cell.Width - 2 * in, cell.Height - 2 * in),
                  rad * 0.6f, C(95, 100, 130));
    } else if (ch != ' ') {
        DrawMark(g, cell, ch, MarkColor(ch, d), d);
    } else if (d.gravity) {                             // empty hole
        float in = std::min(w, h) * 0.14f;
        gp::SolidBrush b(HOLE);
        g.FillEllipse(&b, cell.X + in, cell.Y + in, cell.Width - 2 * in, cell.Height - 2 * in);
    } else if (hover && humanTurn && d.picker == P_NONE) {   // faint preview of your mark
        char s = g_game->get_current_player().get_symbol();
        DrawMark(g, cell, s, WithAlpha(MarkColor(s, d), 80), d);
    }

    if (r == g_lastR && c == g_lastC && ch != ' ')      // last move outline
        StrokeRound(g, gp::RectF(cell.X + 1.5f, cell.Y + 1.5f, cell.Width - 3, cell.Height - 3),
                    rad, ACCENT_HI, 3.0f);
}

static void DrawSide(gp::Graphics& g, int i, float w, float h, bool hover) {
    FillBox(g, w, h, SIDE);
    bool sel = (i == g_cur);
    gp::RectF r(4, 2, w - 8, h - 4);
    if (sel) FillRound(g, r, 10, ACCENT);
    else if (hover) FillRound(g, r, 10, CARD);
    Txt(g, W(g_defs[i].title), gp::RectF(18, 0, w - 22, h), 15,
        sel ? WHITE : (hover ? TEXT : MUTED), sel, gp::StringAlignmentNear);
}

static void DrawMode(gp::Graphics& g, int m, float w, float h, bool hover) {
    static const wchar_t* labels[3] = { L"2 Players", L"vs Random", L"vs Smart AI" };
    FillBox(g, w, h, BG);
    bool sel = (m == g_mode);
    bool avail = (m != 2) || (bool)g_defs[g_cur].makeSmart;
    gp::RectF r(1, 1, w - 2, h - 2);
    FillRound(g, r, 10, sel ? ACCENT : (hover ? CARD_HOT : CARD));
    Txt(g, labels[m], r, 14, sel ? WHITE : (avail ? TEXT : DIM), sel);
}

static void DrawNew(gp::Graphics& g, float w, float h, bool hover, bool pressed) {
    FillBox(g, w, h, BG);
    gp::RectF r(1, 1, w - 2, h - 2);
    FillRound(g, r, 10, pressed ? GOOD : (hover ? GOOD_HI : GOOD));
    Txt(g, L"New Game", r, 15, WHITE, true);
}

static void DrawChip(gp::Graphics& g, int i, float w, float h, bool hover) {
    const GameDef& d = g_defs[g_cur];
    char v = (d.picker == P_NUMBER) ? char('1' + i) : char('A' + i);
    bool on = g_chipOn[i], sel = (v == g_pickSel);
    FillBox(g, w, h, BG);
    gp::RectF r(1, 1, w - 2, h - 2);
    gp::Color fill = sel ? ACCENT : (on ? (hover ? CARD_HOT : CARD) : C(30, 33, 48));
    FillRound(g, r, 9, fill);
    Txt(g, std::wstring(1, (wchar_t)v), r, h * 0.5f,
        sel ? WHITE : (on ? TEXT : DIM), true);
}

static void OnDrawItem(const DRAWITEMSTRUCT* di) {
    int id = (int)di->CtlID;
    float w = float(di->rcItem.right - di->rcItem.left);
    float h = float(di->rcItem.bottom - di->rcItem.top);
    bool hover = (di->hwndItem == g_hover);
    bool pressed = (di->itemState & ODS_SELECTED) != 0;

    gp::Graphics g(di->hDC);
    g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(gp::TextRenderingHintAntiAlias);

    if (id >= ID_CELL0 && id < ID_CELL0 + MAXR * MAXC)  DrawCell(g, id, w, h, hover, pressed);
    else if (id >= ID_GAME0 && id < ID_GAME0 + 16)      DrawSide(g, id - ID_GAME0, w, h, hover);
    else if (id >= ID_MODE0 && id < ID_MODE0 + 3)       DrawMode(g, id - ID_MODE0, w, h, hover);
    else if (id == ID_NEW)                              DrawNew(g, w, h, hover, pressed);
    else if (id >= ID_CHIP0 && id < ID_CHIP0 + 26)      DrawChip(g, id - ID_CHIP0, w, h, hover);
}

// ---------------------------------------------------------------------------
// Repaint helpers
// ---------------------------------------------------------------------------
static void InvalidateGrid() {
    for (int r = 0; r < MAXR; ++r)
        for (int c = 0; c < MAXC; ++c)
            InvalidateRect(g_cells[r][c], nullptr, FALSE);
}
static void InvalidateChips() {
    for (HWND h : g_chips) InvalidateRect(h, nullptr, FALSE);
}
static void SetStatus(const std::string& s) {
    g_statusText = s;
    InvalidateRect(g_hwnd, &g_statusRc, FALSE);
}

// Buttons are owner-drawn, so they need a little help to show hover effects.
static LRESULT CALLBACK BtnProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_MOUSEMOVE && g_hover != h) {
        HWND old = g_hover;
        g_hover = h;
        TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, h, 0 };
        TrackMouseEvent(&t);
        InvalidateRect(h, nullptr, FALSE);
        if (old) InvalidateRect(old, nullptr, FALSE);
        if (g_defs[g_cur].gravity) InvalidateGrid();    // column highlight
    } else if (m == WM_MOUSELEAVE) {
        if (g_hover == h) {
            g_hover = nullptr;
            InvalidateRect(h, nullptr, FALSE);
            if (g_defs[g_cur].gravity) InvalidateGrid();
        }
    } else if (m == WM_ERASEBKGND) {
        return 1;
    } else if (m == WM_SETCURSOR) {
        SetCursor(LoadCursor(nullptr, IDC_HAND));
        return TRUE;
    }
    return CallWindowProcA(g_oldBtnProc, h, m, w, l);
}

static HWND MakeBtn(HWND parent, int id) {
    HWND h = CreateWindowA("BUTTON", "", WS_CHILD | BS_OWNERDRAW, 0, 0, 10, 10,
        parent, (HMENU)(INT_PTR)id, nullptr, nullptr);
    WNDPROC old = (WNDPROC)SetWindowLongPtrA(h, GWLP_WNDPROC, (LONG_PTR)BtnProc);
    if (!g_oldBtnProc) g_oldBtnProc = old;
    return h;
}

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
// Place the board buttons and the number/letter chips for the selected game
// ---------------------------------------------------------------------------
static int GridTop() {
    Picker p = g_defs[g_cur].picker;
    return p == P_NONE ? 124 : (p == P_NUMBER ? 180 : 206);
}

static void LayoutGrid() {
    const GameDef& d = g_defs[g_cur];
    int cell = std::min(120, GRID_PX / std::max(d.rows, d.cols));
    int top = GridTop();
    int availH = CLIENT_H - top - 20;
    int gridW = d.cols * cell, gridH = d.rows * cell;
    int x0 = MX + (MW - gridW) / 2;
    int y0 = top + std::max(0, (availH - gridH) / 2);

    for (int r = 0; r < MAXR; ++r) {
        for (int c = 0; c < MAXC; ++c) {
            HWND h = g_cells[r][c];
            bool used = r < d.rows && c < d.cols && (!d.visible || d.visible(r, c));
            if (used) {
                MoveWindow(h, x0 + c * cell, y0 + r * cell, cell, cell, TRUE);
                ShowWindow(h, SW_SHOW);
            } else {
                ShowWindow(h, SW_HIDE);
            }
        }
    }
}

static void LayoutChips() {
    const GameDef& d = g_defs[g_cur];
    int n = d.picker == P_NUMBER ? 9 : (d.picker == P_LETTER ? 26 : 0);
    for (int i = 0; i < 26; ++i) {
        HWND h = g_chips[i];
        if (i >= n) { ShowWindow(h, SW_HIDE); continue; }
        if (d.picker == P_NUMBER) {
            int size = 44, gap = 8, total = 9 * size + 8 * gap;
            MoveWindow(h, MX + (MW - total) / 2 + i * (size + gap), 122, size, size, TRUE);
        } else {
            int size = 34, gap = 4, total = 13 * size + 12 * gap;
            MoveWindow(h, MX + (MW - total) / 2 + (i % 13) * (size + gap),
                       116 + (i / 13) * (size + 6), size, size, TRUE);
        }
        ShowWindow(h, SW_SHOW);
    }
}

// Numerical: only numbers the current player may play (right parity, unused)
static void RefreshNumberChips() {
    bool odd = g_game->get_current_player().get_symbol() == 1;
    const auto& real = g_game->get_board().get_board_matrix();
    bool used[10] = {};
    for (const auto& row : real)
        for (char ch : row)
            if (ch >= '1' && ch <= '9') used[ch - '0'] = true;

    char first = 0;
    bool selStillOk = false;
    for (int n = 1; n <= 9; ++n) {
        bool ok = ((n % 2 == 1) == odd) && !used[n];
        g_chipOn[n - 1] = ok;
        if (ok && !first) first = char('0' + n);
        if (ok && char('0' + n) == g_pickSel) selStillOk = true;
    }
    if (!selStillOk) g_pickSel = first;
}

// ---------------------------------------------------------------------------
// Redraw everything from the framework's board
// ---------------------------------------------------------------------------
static void Refresh(const std::string& note) {
    const GameDef& d = g_defs[g_cur];
    const bgf::Board<char>& board = g_game->get_board();
    auto disp = board.get_display_matrix();
    const auto& real = board.get_board_matrix();
    g_over = g_game->get_status() != bgf::GameStatus::IN_PROGRESS;

    // find the cell that changed since last time = the move just played
    for (int r = 0; r < d.rows; ++r)
        for (int c = 0; c < d.cols; ++c)
            if (real[r][c] != g_prev[r][c] && real[r][c] != ' ' && real[r][c] != '#') {
                g_lastR = r; g_lastC = c;
            }
    g_prev = real;

    for (int r = 0; r < d.rows; ++r) {
        for (int c = 0; c < d.cols; ++c) {
            if (d.visible && !d.visible(r, c)) continue;
            char ch = disp[r][c];
            // Memory: the display matrix is blank, so use occupancy from the real
            // board; show '?' until the game ends, then reveal the marks.
            if (d.hideMarks && real[r][c] != ' ') ch = g_over ? real[r][c] : '?';
            g_shown[r][c] = ch;
        }
    }

    std::string msg;
    if (g_over) msg = g_game->get_status_message();
    else        msg = note + "Turn: " + g_game->get_current_player().get_name();

    // 5x5: show the running count of three-in-a-rows (count_threes is public)
    if (auto* five = dynamic_cast<const FiveByFiveBoard*>(&board))
        msg += "    [X: " + std::to_string(five->count_threes('X')) +
               "   O: " + std::to_string(five->count_threes('O')) + "]";

    g_statusKind = !g_over ? 0 : (msg.find("Draw") != std::string::npos ? 2 : 1);
    char cs = g_game->get_current_player().get_symbol();
    g_dotColor = (d.picker == P_NUMBER) ? (cs == 1 ? ODD_COL : EVEN_COL) : MarkColor(cs, d);

    if (d.picker == P_NUMBER) RefreshNumberChips();
    SetStatus(msg);
    InvalidateGrid();
    InvalidateChips();
}

// ---------------------------------------------------------------------------
// Start a new game with the selected board and opponent
// ---------------------------------------------------------------------------
static void StartGame(HWND hwnd) {
    const GameDef& d = g_defs[g_cur];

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

    if (g_mode == 0) {
        p2 = std::make_shared<bgf::Player<char>>(d.name2, d.sym2, bgf::PlayerType::HUMAN);
    } else if (g_mode == 2 && d.makeSmart) {
        p2 = d.makeSmart("Smart AI", d.sym2);
    } else {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Computer", d.sym2);
        if (g_mode == 2) note = "(no Smart AI for this game - using Random)  ";
    }

    g_game = std::make_unique<bgf::GameEngine<char>>(
        board, std::array<PlayerPtr, 2>{ p1, p2 }, nullptr);   // nullptr UI: Windows draws the screen

    for (auto& row : g_shown) for (char& ch : row) ch = ' ';
    g_prev = g_game->get_board().get_board_matrix();
    g_lastR = g_lastC = -1;
    g_pickSel = (d.picker == P_LETTER) ? 'A' : 0;
    for (bool& b : g_chipOn) b = true;

    LayoutGrid();
    LayoutChips();
    Refresh(note);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);   // sidebar/mode highlight
}

// ---------------------------------------------------------------------------
// A board button was clicked
// ---------------------------------------------------------------------------
static void OnCell(HWND hwnd, int r, int c) {
    const GameDef& d = g_defs[g_cur];

    if (g_over) { SetStatus("Game over - press New Game."); return; }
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
        if (!g_pickSel) { SetStatus("Pick a value above first."); return; }
        sym = g_pickSel;
    }

    // 1. Human move through the framework (board rules decide if it is legal)
    if (!g_game->submit_move(bgf::Move<char>(r, c, sym))) {
        SetStatus("Invalid move - try another cell.");
        return;
    }
    Refresh("");

    // 2. If it is now the computer's turn, let the framework play it
    if (!g_over && g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
        SetStatus("Computer is thinking...");
        RedrawWindow(hwnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
        HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
        bool ok = g_game->step_ai();
        SetCursor(old);
        Refresh("");
        if (!ok && !g_over) SetStatus("The computer could not find a move.");
    }
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------
static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_hwnd = hwnd;

        for (size_t i = 0; i < g_defs.size(); ++i) {                // sidebar
            g_sideBtn[i] = MakeBtn(hwnd, ID_GAME0 + (int)i);
            MoveWindow(g_sideBtn[i], 12, 84 + (int)i * 40, SIDE_W - 24, 36, TRUE);
            ShowWindow(g_sideBtn[i], SW_SHOW);
        }
        for (int m = 0; m < 3; ++m) {                               // opponent selector
            g_modeBtn[m] = MakeBtn(hwnd, ID_MODE0 + m);
            MoveWindow(g_modeBtn[m], MX + m * 118, 20, 112, 38, TRUE);
            ShowWindow(g_modeBtn[m], SW_SHOW);
        }
        HWND newBtn = MakeBtn(hwnd, ID_NEW);
        MoveWindow(newBtn, MX + 356, 20, MW - 356, 38, TRUE);
        ShowWindow(newBtn, SW_SHOW);

        for (int i = 0; i < 26; ++i) g_chips[i] = MakeBtn(hwnd, ID_CHIP0 + i);
        for (int r = 0; r < MAXR; ++r)
            for (int c = 0; c < MAXC; ++c)
                g_cells[r][c] = MakeBtn(hwnd, ID_CELL0 + r * MAXC + c);

        StartGame(hwnd);
        return 0;
    }

    case WM_DRAWITEM:
        OnDrawItem((const DRAWITEMSTRUCT*)lParam);
        return TRUE;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id >= ID_GAME0 && id < ID_GAME0 + (int)g_defs.size()) {
            g_cur = id - ID_GAME0;
            StartGame(hwnd);
        } else if (id >= ID_MODE0 && id < ID_MODE0 + 3) {
            g_mode = id - ID_MODE0;
            StartGame(hwnd);
        } else if (id == ID_NEW) {
            StartGame(hwnd);
        } else if (id >= ID_CHIP0 && id < ID_CHIP0 + 26) {
            int i = id - ID_CHIP0;
            if (g_chipOn[i]) {
                g_pickSel = (g_defs[g_cur].picker == P_NUMBER) ? char('1' + i) : char('A' + i);
                InvalidateChips();
            }
        } else if (id >= ID_CELL0 && id < ID_CELL0 + MAXR * MAXC) {
            OnCell(hwnd, (id - ID_CELL0) / MAXC, (id - ID_CELL0) % MAXC);
        }
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;                                   // everything is painted in WM_PAINT

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT cr; GetClientRect(hwnd, &cr);
        int Wd = cr.right, Ht = cr.bottom;

        HDC mem = CreateCompatibleDC(hdc);                          // draw off-screen: no flicker
        HBITMAP bmp = CreateCompatibleBitmap(hdc, Wd, Ht);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        {
            gp::Graphics g(mem);
            g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(gp::TextRenderingHintAntiAlias);

            FillBox(g, (float)Wd, (float)Ht, BG);
            gp::SolidBrush sb(SIDE);
            g.FillRectangle(&sb, 0.0f, 0.0f, (float)SIDE_W, (float)Ht);
            Txt(g, L"Board Games", gp::RectF(20, 18, SIDE_W - 30, 34), 24, TEXT, true, gp::StringAlignmentNear);
            Txt(g, L"CS213  -  Assignment 3", gp::RectF(20, 50, SIDE_W - 30, 20), 12, MUTED, false, gp::StringAlignmentNear);

            gp::RectF sr((float)g_statusRc.left, (float)g_statusRc.top,
                         (float)(g_statusRc.right - g_statusRc.left),
                         (float)(g_statusRc.bottom - g_statusRc.top));
            FillRound(g, sr, 12, g_statusKind == 0 ? CARD : (g_statusKind == 1 ? GOOD : AMBER));
            if (g_statusKind == 0) {
                gp::SolidBrush dot(g_dotColor);
                g.FillEllipse(&dot, sr.X + 16, sr.Y + sr.Height / 2 - 6, 12.0f, 12.0f);
            }
            Txt(g, W(g_statusText), sr, 16, g_statusKind == 0 ? TEXT : WHITE, true);
        }
        BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top,
               ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top,
               mem, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    std::srand((unsigned)std::time(nullptr));   // Word X-O's random letters use rand()
    FindDictionary();                           // make dic.txt reachable (see above)
    BuildGames();

    gp::GdiplusStartupInput gsi;
    ULONG_PTR gdiToken = 0;
    gp::GdiplusStartup(&gdiToken, &gsi, nullptr);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "BoardGamesWindow";
    wc.hbrBackground = nullptr;                 // we paint the background ourselves
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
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
    g_game.reset();
    gp::GdiplusShutdown(gdiToken);
    return 0;
}