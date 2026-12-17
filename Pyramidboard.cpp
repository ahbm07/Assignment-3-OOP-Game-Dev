
#include "Pyramidboard.h"

namespace {
    bool is_pyramid_cell(int row, int column) {
        return (row == 0 && column == 2) ||
            (row == 1 && column >= 1 && column <= 3) ||
            (row == 2 && column >= 0 && column <= 4);
    }
}

namespace bgf {

    PyramidBoard::PyramidBoard() : Board(3, 5, blank) {
    }

    bool PyramidBoard::update_board(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        char symbol = move.get_symbol();

        if (!in_bounds(x, y) || !is_pyramid_cell(x, y) || board[x][y] != blank)
            return false;

        board[x][y] = symbol;
        n_moves++;

        return true;
    }

    bool PyramidBoard::is_win(const Player<char>& player) const {
        char s = player.get_symbol();

        for (int i = 0; i < 5; i++) {
           if(board[0][2] == s && board[1][1] == s && board[2][0] == s)
                return true;

            if (board[0][2] == s && board[1][2] == s && board[2][2] == s)
                return true;
            
            if (board[0][2] ==s && board[1][3] == s && board[2][4] == s)
                return true;
            
            if (board[1][1] ==s && board[1][2] == s && board[1][3] == s)
                return true;
            
            if (board[2][0] ==s && board[2][1] == s && board[2][2] == s)
                return true;

            if (board[2][2] ==s && board[2][3] == s && board[2][4] == s)
                return true;

            if(board[2][1] == s && board[2][2] == s && board[2][3] == s)
                return true;
            
        }
        return false;
    }

    bool PyramidBoard::is_draw(const Player<char>& player) const {
        if (is_win(player))
            return false;

        return n_moves == 9;
    }

    std::vector<std::vector<char>> PyramidBoard::get_display_matrix() const {
        return board;
    }

    std::vector<Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
        std::vector<Move<char>> moves;

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (is_pyramid_cell(i, j) && board[i][j] == blank) {
                    moves.emplace_back(i, j, symbol);
                }
            }
        }

        return moves;
    }

    std::unique_ptr<Board<char>> PyramidBoard::clone() const {
        return std::make_unique<PyramidBoard>(*this);
    }

    bool PyramidBoard::undo_move(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || !is_pyramid_cell(x, y) || board[x][y] == blank)
            return false;

        board[x][y] = blank;
        --n_moves;

        return true;
    }
}
