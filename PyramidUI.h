#pragma once

#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include "BoardGame_Framework.h"
#include "PyramidAI.h"

class PyramidUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& name, char symbol, bgf::PlayerType type) {
        if (type == bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<bgf::SmartPlayer>(name, symbol);
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }

public:
    PyramidUI() : bgf::ConsoleUI<char>(3) {}

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
        if (matrix.size() < 3 || matrix[0].size() < 5 ||
            matrix[1].size() < 5 || matrix[2].size() < 5) {
            return;
        }

        std::cout << "\n        [" << matrix[0][2] << "]\n";
        std::cout << "    [" << matrix[1][1] << "] ["
            << matrix[1][2] << "] [" << matrix[1][3] << "]\n";
        std::cout << "[" << matrix[2][0] << "] [" << matrix[2][1] << "] ["
            << matrix[2][2] << "] [" << matrix[2][3] << "] ["
            << matrix[2][4] << "]\n\n";
    }

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::string name1 = prompt_player_name("Player X");
        bgf::PlayerType type1 = prompt_player_type("Player X");
        std::string name2 = prompt_player_name("Player O");
        bgf::PlayerType type2 = prompt_player_type("Player O");
        return { make_player(name1, 'X', type1), make_player(name2, 'O', type2) };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int r, c;
        std::cout << player.get_name() << " (" << player.get_symbol()
            << "), enter row and column (top: 0 2; middle: 1 1-3; bottom: 2 0-4): ";
        if (!(std::cin >> r >> c)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(r, c, player.get_symbol());
    }
};