#include "WordTicTacToe.h"
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>

void WordTicTacToeBoard::load_words() {
    std::ifstream file("dic.txt");
    if (!file.is_open()) {
        std::cout << "Could not open dic.txt\n";
        return;
    }

    std::string w;
    while (file >> w) {
        if (w.size() == 3) {
            for (int i = 0; i < 3; ++i) {
                w[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(w[i])));
            }
            words.push_back(w);
        }
    }
}

WordTicTacToeBoard::WordTicTacToeBoard() : bgf::Board<char>(3, 3, ' ') {
    load_words();
}

bool WordTicTacToeBoard::word_exists(std::string w) const {
    if (w.size() != 3) return false;

    for (int i = 0; i < static_cast<int>(words.size()); ++i) {
        if (words[i] == w) return true;
    }

    std::string rev = "";
    rev += w[2];
    rev += w[1];
    rev += w[0];

    for (int i = 0; i < static_cast<int>(words.size()); ++i) {
        if (words[i] == rev) return true;
    }

    return false;
}

bool WordTicTacToeBoard::check_three(char a, char b, char c) const {
    if (a < 'A' || a > 'Z') return false;
    if (b < 'A' || b > 'Z') return false;
    if (c < 'A' || c > 'Z') return false;

    std::string s = "";
    s += a;
    s += b;
    s += c;

    return word_exists(s);
}

bool WordTicTacToeBoard::has_winner_word() const {
    for (int i = 0; i < 3; ++i) {
        if (check_three(board[i][0], board[i][1], board[i][2])) return true;
        if (check_three(board[0][i], board[1][i], board[2][i])) return true;
    }

    if (check_three(board[0][0], board[1][1], board[2][2])) return true;
    if (check_three(board[0][2], board[1][1], board[2][0])) return true;

    return false;
}

bool WordTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(r, c)) return false;
    if (board[r][c] != ' ') return false;
    if (ch < 'A' || ch > 'Z') return false;

    board[r][c] = ch;
    n_moves++;
    return true;
}

bool WordTicTacToeBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return has_winner_word();
}

bool WordTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves >= 9 && !has_winner_word();
}

bool WordTicTacToeBoard::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_draw(player);
}

std::vector<bgf::Move<char>> WordTicTacToeBoard::get_valid_moves(char symbol) const {
    (void)symbol;
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == ' ') {
                char letter = static_cast<char>('A' + (std::rand() % 26));
                moves.push_back(bgf::Move<char>(r, c, letter));
            }
        }
    }
    return moves;
}

WordTicTacToeUI::WordTicTacToeUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordTicTacToeUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, 'A');
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, 'A', bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> WordTicTacToeUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    char ch;

    while (true) {
        std::cout << player.get_name() << ", enter row (0-2), col (0-2), and letter (A-Z): ";
        if (std::cin >> r >> c >> ch) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            if (r >= 0 && r < 3 && c >= 0 && c < 3 && ch >= 'A' && ch <= 'Z') {
                return bgf::Move<char>(r, c, ch);
            }
        }
        else {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Invalid input. Example: 0 1 A\n";
    }
}