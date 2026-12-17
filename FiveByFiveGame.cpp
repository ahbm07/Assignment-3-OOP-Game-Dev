#include "FiveByFiveGame.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, ' ') {}

bool FiveByFiveBoard::same_three(char a, char b, char c, char sym) const {
    return (a == sym && b == sym && c == sym);
}

int FiveByFiveBoard::count_threes(char sym) const {
    int total = 0;

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (c + 2 < 5 && same_three(board[r][c], board[r][c + 1], board[r][c + 2], sym))
                total++;
            if (r + 2 < 5 && same_three(board[r][c], board[r + 1][c], board[r + 2][c], sym))
                total++;
            if (r + 2 < 5 && c + 2 < 5 && same_three(board[r][c], board[r + 1][c + 1], board[r + 2][c + 2], sym))
                total++;
            if (r + 2 < 5 && c - 2 >= 0 && same_three(board[r][c], board[r + 1][c - 1], board[r + 2][c - 2], sym))
                total++;
        }
    }

    return total;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (n_moves >= 24) return false;
    if (!in_bounds(r, c)) return false;
    if (board[r][c] != ' ') return false;

    board[r][c] = sym;
    n_moves++;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char p1 = player.get_symbol();
    char p2 = (p1 == 'X') ? 'O' : 'X';
    return count_threes(p1) > count_threes(p2);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;

    char p1 = player.get_symbol();
    char p2 = (p1 == 'X') ? 'O' : 'X';
    return count_threes(p1) < count_threes(p2);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    if (n_moves < 24) return false;

    return count_threes('X') == count_threes('O');
}

bool FiveByFiveBoard::game_is_over(const bgf::Player<char>& player) const {
    return n_moves >= 24 || is_win(player) || is_lose(player) || is_draw(player);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] == ' ') {
                moves.push_back(bgf::Move<char>(r, c, symbol));
            }
        }
    }
    return moves;
}

FiveByFiveUI::FiveByFiveUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char syms[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, syms[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> FiveByFiveUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;

    while (true) {
        std::cout << player.get_name() << " (" << player.get_symbol() << "), row and col (0-4): ";
        if (std::cin >> r >> c && r >= 0 && r < 5 && c >= 0 && c < 5) {
            return bgf::Move<char>(r, c, player.get_symbol());
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input.\n";
    }
}