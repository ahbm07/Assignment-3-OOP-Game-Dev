cmake_minimum_required(VERSION 3.20)
project(BoardGamesGUI)

set(CMAKE_CXX_STANDARD 20)

add_executable(BoardGamesGUI WIN32
        GamesGUI.cpp
        XO_Game.cpp
        SUS.cpp
        FNR.cpp
        FiveByFiveGame.cpp
        WordTicTacToe.cpp
        MiserGame.cpp
        DiamondGame.cpp
        4Board.cpp
        Pyramidboard.cpp
        NumericalBoard.cpp
        MemoryBoard.cpp
        ObstacleBoard.cpp)

target_link_libraries(BoardGamesGUI gdiplus)