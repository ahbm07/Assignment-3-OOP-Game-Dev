
#ifndef ASS3_OBSTACLEBOARD_H
#define ASS3_OBSTACLEBOARD_H

#include"BoardGame_Framework.h"
#include<random>
#include<vector>

namespace bgf {
    class ObstacleBoard:public Board<char> {
    private:
        static constexpr char blank = ' ';
        static constexpr char Obstacle = '#';

        int GenerateRandomNumber();
        void addObstacle();

    public :
        ObstacleBoard();

        bool update_board(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;
        std::vector<Move<char>> get_valid_moves(char symbol) const override;
        std::unique_ptr<Board<char>> clone() const override;
        bool undo_move(const Move<char>& move) override;
    };
}

#endif //ASS3_OBSTACLEBOARD_H