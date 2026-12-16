
#include "DiamondGame.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

using namespace bgf;

// ================= DiamondBoard =================

DiamondBoard::DiamondBoard() : Board<char>(7, 7, blank) {}

bool DiamondBoard::isValidPosition(int r, int c) {
    return std::abs(r - 3) + std::abs(c - 3) <= 3;
}

bool DiamondBoard::CheckLine(int row, int col, int dr, int dc, int length, char symbol) const {
    for (int i = 0; i < length; i++) {
        int currentRow = row + i * dr;
        int currentCol = col + i * dc;
        if (currentRow < 0 || currentRow >= rows || currentCol < 0 || currentCol >= columns ||
            !isValidPosition(currentRow, currentCol)) {
            return false;
        }
        if (board[currentRow][currentCol] != symbol) {
            return false;
        }
    }
    return true;
}

bool DiamondBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != blank || !isValidPosition(x, y))
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool DiamondBoard::is_win(const Player<char>& player) const {
    int dr[] = {0, 1, 1, 1};
    int dc[] = {1, 0, 1, -1};
    char s = player.get_symbol();
    bool Line3[4] = {};
    bool Line4[4] = {};

    // Check the four directions
    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < 7; col++) {
            if (!isValidPosition(row, col) || board[row][col] != s) {
                continue;
            }

            for (int d = 0; d < 4; d++) {
                if (!Line3[d]) {
                    Line3[d] = CheckLine(row, col, dr[d], dc[d], 3, s);
                }
                if (!Line4[d]) {
                    Line4[d] = CheckLine(row, col, dr[d], dc[d], 4, s);
                }
            }
        }
    }

    // Compare directions
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (i != j && Line3[i] && Line4[j])
                return true;
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::vector<std::vector<char>> DiamondBoard::get_display_matrix() const {
    std::vector<std::vector<char>> m = board;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            if (!isValidPosition(r, c))
                m[r][c] = '#';
        }
    }
    return m;
}

std::vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == blank && isValidPosition(i, j))
                moves.push_back(Move<char>(i, j, symbol));
        }
    }
    return moves;
}

std::unique_ptr<Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

bool DiamondBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();


    if (!in_bounds(x, y) ||!isValidPosition(x,y)|| board[x][y] == blank) {
        return false;
    }


    board[x][y] = blank;
    --n_moves;
    return true;
}

// ================= DiamondMinimaxPlayer =================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : Player<char>(std::move(name), symbol, PlayerType::AI) {}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))  return 10 - depth;
    if (sim_board.is_win(opp_probe))   return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (depth > 3)
        return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<Move<char>> DiamondMinimaxPlayer::choose_move() {
    const Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<Move<char>> best_move = std::nullopt;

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

// ================= DiamondUI =================

DiamondUI::DiamondUI() : ConsoleUI<char>(7) {}

std::array<std::shared_ptr<Player<char>>, 2> DiamondUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<Player<char>> {
        std::string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
            case PlayerType::RANDOM:
                return std::make_shared<RandomPlayer<char>>(name, symbol);
            case PlayerType::AI:
                return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
            case PlayerType::HUMAN:
            default:
                return std::make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<Move<char>> DiamondUI::get_human_move(const Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and column (0-6): ";
    while (!(std::cin >> r >> c) || r < 0 || r > 6 || c < 0 || c > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }
    return Move<char>(r, c, player.get_symbol());
}