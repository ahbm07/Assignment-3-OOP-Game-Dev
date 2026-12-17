#include "BoardGame_Framework.h"
#include "NumericalUI.h"
#include "MemoryUI.h"
#include "MemoryBoard.h"
#include "NumericalBoard.h"
#include "4UI.h"
#include "4Board.h"
#include "FiveByFiveGame.h"
#include "ObstacleBoard.h"
#include "ObstaclesUI.h"
#include "SUS.h"
#include "FNR.h"
#include "MiserGame.h"
#include "DiamondGame.h"
#include "WordTicTacToe.h"
#include "PyramidBoard.h"
#include "PyramidUI.h"
#include <iostream>
void play_nxo() {
    auto ui = std::make_shared<bgf::NumericalUI>();
    auto board = std::make_shared<bgf::NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_mxo() {
    auto ui = std::make_shared<bgf::memoryUI>();
    auto board = std::make_shared<bgf::MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_4xo() {
    auto ui = std::make_shared<FourInARowUI>();
    auto board = std::make_shared<bgf::FourInARowBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    ui->display_board_matrix(board->get_board_matrix());
}

void play_Pyramidxo() {
    auto ui = std::make_shared<PyramidUI>();
    auto board = std::make_shared<bgf::PyramidBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    ui->display_board_matrix(board->get_board_matrix());
}


void play_5x5() {
    auto ui = std::make_shared<FiveByFiveUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word_xo() {
    auto ui = std::make_shared<WordTicTacToeUI>();
    auto board = std::make_shared<WordTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<bgf::SUSConsoleUI>();
    auto board = std::make_shared<bgf::SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_obstacle_xo() {
    auto ui = std::make_shared<ObstaclesUI>();
    auto board = std::make_shared<bgf::ObstacleBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_miser_xo() {
    auto ui = std::make_shared<MiserUI>();
    auto board = std::make_shared<MiserBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_fnr() {
    auto ui = std::make_shared<bgf::FNRConsoleUI>();
    auto board = std::make_shared<bgf::FNRBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond_xo() {
    auto ui = std::make_shared<DiamondUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
                << "1. Numerical X-O (3x3)\n"
                << "2. Memory X-O (3x3)\n"
                <<"3. 4*4 X-0 (4x4)\n"
                <<"4. Pyramid X-O\n"
                <<"5. 5x5 X-O\n"
                <<"6. Word X-O\n"
                <<"7. SUS X-O\n"
                <<"8. Obstacles X-O\n"
                <<"9. Miser X-0\n"
                <<"10. FNR X-O\n"
                <<"11. Diamond X-O\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1:
                play_nxo();
                break;
            case 2:
                play_mxo();
                break;
            case 3:
                play_4xo();
                break;
            case 4:
                play_Pyramidxo();
                break;
            case 5:
                play_5x5();
                break;
            case 6:
                play_word_xo();
                break;
            case 7:
                play_sus();
                break;
            case 8:
                play_obstacle_xo();
                break;
            case 9:
                play_miser_xo();
                break;
            case 10:
                play_fnr();
                break;
            case 11:
                play_diamond_xo();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}
