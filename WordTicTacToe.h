#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class WordTicTacToeBoard : public bgf::Board<char> {
private:
    std::vector<std::string> words;

    void load_words();
    bool word_exists(std::string w) const;
    bool check_three(char a, char b, char c) const;
    bool has_winner_word() const;

public:
    WordTicTacToeBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordTicTacToeUI : public bgf::ConsoleUI<char> {
public:
    WordTicTacToeUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};