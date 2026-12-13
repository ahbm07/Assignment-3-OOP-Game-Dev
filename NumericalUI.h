#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>




namespace bgf {

    class NumericalUI : public ConsoleUI<char> {
    public:
        NumericalUI() : ConsoleUI<char>(3) {}

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;
    };

}
