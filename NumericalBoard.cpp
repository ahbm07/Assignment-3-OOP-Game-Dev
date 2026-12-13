#include "NumericalUI.h"
#include "NumericalBoard.h"
#include <set>







namespace bgf {
    NumericalBoard::NumericalBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    }

    bool bgf::NumericalBoard::update_board(const bgf::Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();
        char sym = move.get_symbol();

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == sym) return false;
            }
        }
        if ((sym - '0') % 2 != (n_moves + 1) % 2)
            return false;

        if (!in_bounds(x, y) || board[x][y] != BLANK) {
            return false;
        }

        board[x][y] = sym;
        ++n_moves;
        return true;
    }

    bool NumericalBoard::undo_move(const bgf::Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) || board[x][y] == BLANK) {
            return false;
        }

        board[x][y] = BLANK;
        --n_moves;
        return true;
    }

    bool NumericalBoard::is_win(const bgf::Player<char>& player) const {
        char s = player.get_symbol();

        for (int i = 0; i < 3; ++i) {
            if ((board[i][0] - '0' + board[i][1] - '0' + board[i][2] - '0' == 15) ||
                (board[0][i] - '0' + board[1][i] - '0' + board[2][i] - '0' == 15)) {
                return true;
                }
        }

        return (board[0][0] - '0' + board[1][1] - '0' + board[2][2] - '0' == 15) ||
            (board[0][2] - '0' + board[1][1] - '0' + board[2][0] - '0' == 15);
    }

    bool NumericalBoard::is_draw(const bgf::Player<char>& player) const {
        return n_moves == 9 && !is_win(player);
    }

    std::unique_ptr<bgf::Board<char>> NumericalBoard::clone() const {
        return std::make_unique<NumericalBoard>(*this);
    }

    std::vector<bgf::Move<char>> NumericalBoard::get_valid_moves(char symbol) const {
        std::vector<bgf::Move<char>> moves;
        moves.reserve(9 - n_moves);
        std::set<char> st{'1', '3', '5', '7', '9'};
        if (n_moves & 1) st = {'2', '4', '6', '8'};
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (st.count(board[i][j]))
                    st.erase(board[i][j]);
            }
        }
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    for (const char &c: st)
                        moves.emplace_back(i, j, c);
                }
            }
        }
        return moves;
    }

}