#include "ObstaclesUI.h"
#include <iostream>
#include <limits>
#include <string>

ObstaclesUI::ObstaclesUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstaclesUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char syms[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, syms[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> ObstaclesUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;

    while (true) {
        std::cout << player.get_name() << " (" << player.get_symbol() << "), row and col (0-5): ";
        if (std::cin >> r >> c && r >= 0 && r < 6 && c >= 0 && c < 6) {
            return bgf::Move<char>(r, c, player.get_symbol());
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input.\n";
    }
}