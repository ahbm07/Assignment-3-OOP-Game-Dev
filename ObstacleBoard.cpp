#include "ObstacleBoard.h"

namespace bgf {

    int ObstacleBoard::GenerateRandomNumber() {
        static std::mt19937 rd{std::random_device{}()};
        std::uniform_int_distribution<int> dist{0, 5};
        return dist(rd);
    }

    void ObstacleBoard::addObstacle() {
        while (true) {
            int _row=GenerateRandomNumber();
            int _col=GenerateRandomNumber();
            if (board[_row][_col]!=blank)
                continue;
            else {
                board[_row][_col]=Obstacle;

                break;
            }
        }
    }

    ObstacleBoard::ObstacleBoard() : Board<char>(6, 6, blank) {

    }

    bool ObstacleBoard::update_board(const Move<char>& move)
    {
        int x = move.get_x();
        int y = move.get_y();
        char symbol = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != blank)
            return false;

        board[x][y] = symbol;
        n_moves++;
        if (n_moves==36)
            return true;
        else if (n_moves%2==0) {
            addObstacle();
            addObstacle();
            n_moves+=2;
        }
        return true;
    }

    bool ObstacleBoard::is_win(const Player<char>& player) const {
        char s = player.get_symbol();
        for (int i = 0; i < 6; i++) {
            if (board[0][i] == s && board[1][i] == s && board[2][i] == s&&board[3][i]==s)
                return true;
            else if (board[1][i] == s && board[2][i] == s && board[3][i] == s&&board[4][i]==s)
                return true;
            else if (board[2][i] == s && board[3][i] == s && board[4][i]==s&&board[5][i]==s)
                return true;
            if (board[i][0] == s && board[i][1] == s && board[i][2] == s&&board[i][3]==s)
                return true;
            else if (board[i][1] == s && board[i][2] == s && board[i][3] == s&&board[i][4]==s)
                return true;
            else if (board[i][2] == s && board[i][3] == s && board[i][4]==s&&board[i][5]==s)
                return true;

        }

        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                if (board[r][c] == s && board[r+1][c+1] == s &&
                    board[r+2][c+2] == s && board[r+3][c+3] == s)
                    return true;
            }
        }

        for (int r = 0; r < 3; r++) {
            for (int c = 3; c < 6; c++) {
                if (board[r][c] == s && board[r+1][c-1] == s &&
                   board[r+2][c-2] == s && board[r+3][c-3] == s)
                    return true;
            }
        }

        return false;

    }

    bool ObstacleBoard::is_draw(const Player<char>& player) const {

        if (is_win(player))
            return false;

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == blank)
                    return false;
            }
        }
        return true;

    }

    std::vector<Move<char>> ObstacleBoard::get_valid_moves(char symbol) const {
        std::vector<Move<char>> moves;
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == blank)
                    moves.push_back(Move<char>(i, j, symbol));
            }
        }
        return moves;
    }

    std::unique_ptr<Board<char>> ObstacleBoard::clone() const {
        return std::make_unique<ObstacleBoard>(*this);
    }

    bool ObstacleBoard::undo_move(const Move<char>& move) {
        int x = move.get_x();
        int y = move.get_y();

        if (!in_bounds(x, y) ||board[x][y] == blank ||board[x][y] == Obstacle)
        {
            return false;
        }

        board[x][y] = blank;
        --n_moves;

        return true;
    }

}