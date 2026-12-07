#include <iostream>
#include <vector>
#include <iomanip>
#include <memory>
#include <optional>
#include <array>
#include "BoardGame_Framework.h"
#pragma once

using namespace bgf;
using namespace std;

class memoryUI: public ConsoleUI<char> {
public:
    memoryUI() : ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
