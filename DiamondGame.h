

#ifndef ASS3_DIAMONDGAME_H
#define ASS3_DIAMONDGAME_H


#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char blank = ' ';
    static bool isValidPosition(int r, int c);
    bool CheckLine(int row, int col, int dr, int dc, int length, char symbol) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool undo_move(const bgf::Move<char>& move) override;
};

class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondUI : public bgf::ConsoleUI<char> {
public:
    DiamondUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif //ASS3_DIAMONDGAME_H
