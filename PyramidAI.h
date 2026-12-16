#pragma once

#include <memory>
#include <optional>
#include <string>
#include "BoardGame_Framework.h"

namespace bgf {

    class SmartPlayer : public Player<char> {
    private:
        static constexpr int WIN = 100;
        static constexpr int INF = 1000;

        static char opponent_of(char s) {
            return s == 'X' ? 'O' : 'X';
        }

    
        static int negamax(Board<char>& board, char turn, int depth, int alpha, int beta) {
            char opp = opponent_of(turn);

            
            Player<char> previous("", opp, PlayerType::AI);
            if (board.is_win(previous))
                return -WIN + depth;

            auto moves = board.get_valid_moves(turn);
            if (moves.empty())
                return 0;

            int best = -INF;
            for (const auto& move : moves) {
                board.update_board(move);
                
                int score = -negamax(board, opp, depth + 1, -beta, -alpha);
                board.undo_move(move);

                if (score > best) best = score;
                if (best > alpha) alpha = best;
                if (alpha >= beta) break; 
            }
            return best;
        }

    public:
        SmartPlayer(const std::string& name, char symbol)
            : Player<char>(name, symbol, PlayerType::AI) {}

        static std::optional<Move<char>> find_best_move(const Board<char>& real_board, char me) {
            
            std::unique_ptr<Board<char>> board = real_board.clone();

            std::optional<Move<char>> best_move;
            int best_score = -INF;

            for (const auto& move : board->get_valid_moves(me)) {
                board->update_board(move);
                int score = -negamax(*board, opponent_of(me), 1, -INF, -best_score);
                board->undo_move(move);

                if (score > best_score) {
                    best_score = score;
                    best_move = move;
                }
            }
            return best_move;
        }

        std::optional<Move<char>> choose_move() override {
            const Board<char>* board = get_board_ptr();
            if (!board) return std::nullopt;
            return find_best_move(*board, get_symbol());
        }
    };
}
