
#include "MemoryBoard.h"

namespace bgf {

    MemoryBoard::MemoryBoard() : Board(3, 3, blank) {
    }

    bool MemoryBoard::update_board(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        char symbol = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != blank)
            return false;

        board[x][y] = symbol;
        n_moves++;

        return true;
    }

    bool MemoryBoard::is_win(const Player<char>& player) const {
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

    bool MemoryBoard::is_draw(const Player<char>& player) const {
        if (is_win(player))
            return false;

        return n_moves == rows * columns;
    }

    std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
        return std::vector<std::vector<char>>(
            rows, std::vector<char>(columns, blank)
        );
    }

    std::vector<Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
        std::vector<Move<char>> moves;

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == blank) {
                    moves.push_back(Move<char>(i, j, symbol));
                }
            }
        }

        return moves;
    }

    std::unique_ptr<Board<char>> MemoryBoard::clone() const {
        return std::make_unique<MemoryBoard>(*this);
    }

    bool MemoryBoard::undo_move(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] == blank)
            return false;

        board[x][y] = blank;
        --n_moves;

        return true;
    }
}
