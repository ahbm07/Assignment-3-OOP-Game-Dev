#include "NumericalUI.h"
#include <iostream>
#include <limits>
#include <string>
#include <set>




namespace bgf {

    std::array<std::shared_ptr<Player<char>>, 2> NumericalUI::setup_players() {
        std::string name1 = prompt_player_name("Player 1 (Odd)");
        PlayerType type1 = prompt_player_type("Player 1 (Odd)");

        std::string name2 = prompt_player_name("Player 2 (Even)");
        PlayerType type2 = prompt_player_type("Player 2 (Even)");

        std::shared_ptr<Player<char>> p1;
        if (type1 == PlayerType::RANDOM) {
            p1 = std::make_shared<RandomPlayer<char>>(name1, 1);
        }
        else {
            p1 = std::make_shared<Player<char>>(name1, 1, type1);
        }

        std::shared_ptr<Player<char>> p2;
        if (type2 == PlayerType::RANDOM) {
            p2 = std::make_shared<RandomPlayer<char>>(name2, 2);
        }
        else {
            p2 = std::make_shared<Player<char>>(name2, 2, type2);
        }

        return { p1, p2 };
    }

    std::optional<Move<char>> NumericalUI::get_human_move(const Player<char>& player) {
        std::string parity = (player.get_symbol() == 1)
            ? "odd (1, 3, 5, 7, 9)"
            : "even (2, 4, 6, 8)";

        std::cout << player.get_name() << " (" << parity << ") - enter row, col, and number: ";

        int row = 0, col = 0; char num = 0;
        if (!(std::cin >> row >> col >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }

        return Move<char>(row, col, num);
    }

} 