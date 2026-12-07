#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>

namespace bgf {

    class NumericalUI : public ConsoleUI<int> {
    public:
        NumericalUI() : ConsoleUI<int>(3) {}

        std::array<std::shared_ptr<Player<int>>, 2> setup_players() override;
        std::optional<Move<int>> get_human_move(const Player<int>& player) override;
    };

} // namespace bgf#pragma once
