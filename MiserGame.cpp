#include "MiserGame.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;

// ================= MiserBoard =================

MiserBoard::MiserBoard() : Board<char>(3, 3, blank) {}

bool MiserBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != blank)
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool MiserBoard::is_win(const Player<char>& player) const {
    return false;
}

bool MiserBoard::is_lose(const Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s)
            return true;
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s)
            return true;
    }

    if (board[0][0] == s && board[1][1] == s && board[2][2] == s)
        return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s)
        return true;

    return false;
}

bool MiserBoard::is_draw(const Player<char>& player) const {
    if (is_lose(player))
        return false;
    return n_moves == 9;
}

std::vector<Move<char>> MiserBoard::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == blank)
                moves.push_back(Move<char>(i, j, symbol));
        }
    }
    return moves;
}

std::unique_ptr<Board<char>> MiserBoard::clone() const {
    return std::make_unique<MiserBoard>(*this);
}

bool MiserBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == blank)
        return false;

    board[x][y] = blank;
    --n_moves;
    return true;
}

// ================= MiserMinimaxPlayer =================

MiserMinimaxPlayer::MiserMinimaxPlayer(std::string name, char symbol)
    : Player<char>(std::move(name), symbol, PlayerType::AI) {}

char MiserMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int MiserMinimaxPlayer::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_lose(self_probe)) return depth - 10;
    if (sim_board.is_lose(opp_probe))  return 10 - depth;
    if (sim_board.is_draw(self_probe)) return 0;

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

std::optional<Move<char>> MiserMinimaxPlayer::choose_move() {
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

// ================= MiserUI =================

MiserUI::MiserUI() : ConsoleUI<char>(3) {}

std::array<std::shared_ptr<Player<char>>, 2> MiserUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<Player<char>> {
        std::string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
            case PlayerType::RANDOM:
                return std::make_shared<RandomPlayer<char>>(name, symbol);
            case PlayerType::AI:
                return std::make_shared<MiserMinimaxPlayer>(name, symbol);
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

std::optional<Move<char>> MiserUI::get_human_move(const Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and column (0-2): ";
    while (true) {
        if (!(std::cin >> r >> c) || r < 0 || r > 2 || c < 0 || c > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter two numbers (0-2): ";
            continue;
        }
        break;
    }
    return Move<char>(r, c, player.get_symbol());
}