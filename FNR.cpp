#include "FNR.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace bgf {
    FNRBoard::FNRBoard()
        : bgf::Board<char>(6, 7, BLANK) {
    }

    bool FNRBoard::update_board(const bgf::Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        char sym = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != BLANK || (x < 5 && board[x + 1][y] == BLANK)) {
            return false;
        }

        board[x][y] = sym;
        ++n_moves;
        return true;
    }

    bool FNRBoard::undo_move(const bgf::Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] == BLANK) {
            return false;
        }

        board[x][y] = BLANK;
        --n_moves;
        return true;
    }

    bool FNRBoard::is_win(const bgf::Player<char>& player) const {
        char s = player.get_symbol();

        for (int i{}; i < 6; i++) {
            for (int j{}; j < 7; j++) {
                if (board[i][j] == s) {
                    if (in_bounds(i + 3, j)) {
                        if (board[i + 1][j] == s && board[i + 2][j] == s && board[i + 3][j] == s) {
                            return true;
                        }
                    }
                    if (in_bounds(i, j + 3)) {
                        if (board[i][j + 1] == s && board[i][j + 2] == s && board[i][j + 3] == s) {
                            return true;
                        }
                    }
                    if (in_bounds(i + 3, j + 3)) {
                        if (board[i + 1][j + 1] == s && board[i + 2][j + 2] == s && board[i + 3][j + 3] == s) {
                            return true;
                        }
                    }
                    if (in_bounds(i + 3, j - 3)) {
                        if (board[i + 1][j - 1] == s && board[i + 2][j - 2] == s && board[i + 3][j - 3] == s) {
                            return true;
                        }
                    }
                }
            }
        }

        return false;
    }

    bool FNRBoard::is_draw(const bgf::Player<char>& player) const {
        return n_moves == 42 && !is_win(player);
    }

    std::unique_ptr<bgf::Board<char>> FNRBoard::clone() const {
        return std::make_unique<FNRBoard>(*this);
    }

    std::vector<bgf::Move<char>> FNRBoard::get_valid_moves(char symbol) const {
        std::vector<bgf::Move<char>> moves;
        moves.reserve(42 - n_moves);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK && (i == 5 || board[i + 1][j] != BLANK)) {
                    moves.emplace_back(i, j, symbol);
                }
            }
        }
        return moves;
    }

    static std::vector<bgf::Move<char>> drop_moves(const bgf::Board<char>& b, char symbol) {
        std::vector<bgf::Move<char>> moves;
        for (int col : {3, 2, 4, 1, 5, 0, 6}) {
            for (int row = 5; row >= 0; --row) {
                if (b.get_cell(row, col) == ' ') {
                    moves.emplace_back(row, col, symbol);
                    break;
                }
            }
        }
        return moves;
    }

    FNRMinimaxPlayer::FNRMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
    }

    char FNRMinimaxPlayer::opponent_symbol() const {
        return (this->symbol == 'X') ? 'O' : 'X';
    }

    int FNRMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

        if (sim_board.is_win(self_probe)) return 10 - depth;
        if (sim_board.is_win(opp_probe)) return depth - 10;
        if (sim_board.is_draw(self_probe)) return 0;
        if (depth == 5) return 0; // stop looking ahead (the full game is too big)

        if (is_maximizing) {
            int best_score = std::numeric_limits<int>::min();
            for (const auto& move : drop_moves(sim_board, this->symbol)) {
                sim_board.update_board(move);
                best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
                sim_board.undo_move(move);
            }
            return best_score;
        }
        else {
            int best_score = std::numeric_limits<int>::max();
            for (const auto& move : drop_moves(sim_board, opponent_symbol())) {
                sim_board.update_board(move);
                best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
                sim_board.undo_move(move);
            }
            return best_score;
        }
    }

    std::optional<bgf::Move<char>> FNRMinimaxPlayer::choose_move() {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return std::nullopt;

        std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
        if (!sim_board) return std::nullopt;

        std::vector<bgf::Move<char>> candidates = drop_moves(*sim_board, this->symbol);
        if (candidates.empty()) return std::nullopt;

        int best_score = std::numeric_limits<int>::min();
        std::optional<bgf::Move<char>> best_move = std::nullopt;

        for (const auto& move : candidates) {
            sim_board->update_board(move);
            int score = minimax(*sim_board, 0, false);
            sim_board->undo_move(move);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }

        return best_move;
    }


    FNRConsoleUI::FNRConsoleUI()
        : bgf::ConsoleUI<char>(3) {
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> FNRConsoleUI::setup_players() {
        auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
                case bgf::PlayerType::RANDOM:
                    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
                case bgf::PlayerType::AI:
                    return std::make_shared<FNRMinimaxPlayer>(name, symbol);
                case bgf::PlayerType::HUMAN:
                default:
                    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        };

        return {
            create_player("Player X", 'X'),
            create_player("Player O", 'O')
        };
    }

    std::optional<bgf::Move<char>> FNRConsoleUI::get_human_move(const bgf::Player<char>& player) {
        int x, y;
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter x (0 to 5) and y (0 to 6): ";

        while (!(std::cin >> x >> y) || x < 0 || x > 5 || y < 0 || y > 6) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two numbers first from 0 to 5 and second from 0 to 6: ";
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }
}