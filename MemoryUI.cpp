#include <iostream>
#include <vector>   
#include <iomanip>
#include <memory>
#include <optional>
#include <array>
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <memory>
#include <string>

using namespace bgf;
using namespace std;





HWND g_cells[3][3];
HWND g_statusText;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;
int g_lastRow = -1;
int g_lastCol = -1;

void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char ch = board[r][c];
            if (!isOver && ch != ' ' && !(r == g_lastRow && c == g_lastCol))
                ch = '?';
            char label[2] = { ch, '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name();
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

void StartGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<XOBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<XOMinimaxPlayer>("AI", 'O');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);

    g_lastRow = -1;
    g_lastCol = -1;
    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)2, nullptr, nullptr);

        g_statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 310, 25, hwnd, nullptr, nullptr, nullptr);

        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = 100 + (r * 3 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) StartGame(hwnd, true);
        if (id == 2) StartGame(hwnd, false);

        if (id >= 100 && id <= 108) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;
            char sym = g_game->get_current_player().get_symbol();

            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                g_lastRow = row;
                g_lastCol = col;
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
            else {
                SetWindowTextA(g_statusText, "Cell already taken! Try another.");
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "XOWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("XOWindow", "Memory X-O Game",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 365, 465,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}