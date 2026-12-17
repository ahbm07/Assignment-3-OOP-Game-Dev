cmake_minimum_required(VERSION 3.16)
project(FCAI_BoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Shared game boards and AI logic (all unchanged)
set(GAME_SOURCES
        NumericalBoard.cpp
        MemoryBoard.cpp
        4Board.cpp
        Pyramidboard.cpp
        FiveByFiveGame.cpp
        WordTicTacToe.cpp
        SUS.cpp
        ObstacleBoard.cpp
        MiserGame.cpp
        FNR.cpp
        DiamondGame.cpp
        XO_Game.cpp
)

set(GAME_HEADERS
        BoardGame_Framework.h
        NumericalBoard.h
        NumericalUI.h
        MemoryBoard.h
        4Board.h
        4AI.h
        Pyramidboard.h
        PyramidAI.h
        FiveByFiveGame.h
        WordTicTacToe.h
        SUS.h
        ObstacleBoard.h
        MiserGame.h
        FNR.h
        DiamondGame.h
        XO_Game.h
)

# ==================== Win32 GUI Target ====================
if(WIN32)
    add_executable(FCAI_BoardGames_GUI WIN32
            GamesGUI.cpp
            ${GAME_SOURCES}
            ${GAME_HEADERS}
    )

    target_include_directories(FCAI_BoardGames_GUI PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(FCAI_BoardGames_GUI PRIVATE gdi32 user32)

    if(MSVC)
        target_compile_definitions(FCAI_BoardGames_GUI PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    # Copy dic.txt next to the built executable for Word Tic-Tac-Toe
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt")
        add_custom_command(TARGET FCAI_BoardGames_GUI POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt"
                "$<TARGET_FILE_DIR:FCAI_BoardGames_GUI>/dic.txt"
                COMMENT "Copying dic.txt next to FCAI_BoardGames_GUI"
        )
    endif()

    set_target_properties(FCAI_BoardGames_GUI PROPERTIES
            VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:FCAI_BoardGames_GUI>"
    )
else()
    message(WARNING "FCAI_BoardGames_GUI requires Windows (Win32 API).")
endif()

# ==================== Optional Console Target ====================
# Keep OFF until the compile errors in main.cpp and 4UI.h are fixed.
option(BUILD_CONSOLE "Build the console menu executable" OFF)
if(BUILD_CONSOLE)
    add_executable(FCAI_BoardGames_Console
            main.cpp
            NumericalUI.cpp
            ObstaclesUI.cpp
            ${GAME_SOURCES}
            ${GAME_HEADERS}
            MemoryUI.h
            4UI.h
            PyramidUI.h
            ObstaclesUI.h
    )

    target_include_directories(FCAI_BoardGames_Console PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt")
        add_custom_command(TARGET FCAI_BoardGames_Console POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/dic.txt"
                "$<TARGET_FILE_DIR:FCAI_BoardGames_Console>/dic.txt"
                COMMENT "Copying dic.txt next to FCAI_BoardGames_Console"
        )
    endif()

    set_target_properties(FCAI_BoardGames_Console PROPERTIES
            VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:FCAI_BoardGames_Console>"
    )
endif()