#pragma once

#include "BoardGame_Framework.h"
#include <memory>




namespace bgf {

    class NumericalBoard : public bgf::Board<char> {
    private:
        static constexpr char BLANK = ' ';

    public:
        NumericalBoard();

        bool update_board(const bgf::Move<char>& move) override;
        bool undo_move(const bgf::Move<char>& move) override;
        bool is_win(const bgf::Player<char>& player) const override;
        bool is_draw(const bgf::Player<char>& player) const override;

        std::unique_ptr<bgf::Board<char>> clone() const override;
        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    };

}