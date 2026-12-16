#include <memory>
#include "BoardGame_Framework.h"
#include "Pyramidboard.h"
#include "PyramidUI.h"

int main()
{
    auto ui = std::make_shared<PyramidUI>();
    auto board = std::make_shared<bgf::PyramidBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    ui->display_board_matrix(board->get_board_matrix());
    return 0;
}