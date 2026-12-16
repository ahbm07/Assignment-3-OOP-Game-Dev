
#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <memory>

namespace bgf {

    class PyramidBoard : public Board<char> {

    private:
        static constexpr char blank = ' ';

    public:
        PyramidBoard();

        bool update_board(const Move<char>& move) override;

        bool is_win(const Player<char>& player) const override;

        bool is_draw(const Player<char>& player) const override;

        std::vector<std::vector<char>> get_display_matrix() const override;

        std::vector<Move<char>> get_valid_moves(char symbol) const override;

        std::unique_ptr<Board<char>> clone() const override;

        bool undo_move(const Move<char>& move) override;
    };
}



