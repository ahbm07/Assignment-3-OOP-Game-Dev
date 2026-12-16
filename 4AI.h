#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include "BoardGame_Framework.h"

namespace bgf {

    class FourSmartPlayer : public Player<char> {
    private:
        
        static constexpr std::array<uint16_t, 10> LINES = {
            0x000F, 0x00F0, 0x0F00, 0xF000,   
            0x1111, 0x2222, 0x4444, 0x8888,   
            0x8421, 0x1248                    
        };

        
        std::unordered_map<uint32_t, int> memo;

        static bool wins(uint16_t pieces) {
            for (uint16_t line : LINES)
                if ((pieces & line) == line) return true;
            return false;
        }

        
        static bool dead_draw(uint16_t a, uint16_t b) {
            for (uint16_t line : LINES)
                if (!(a & line) || !(b & line)) return false;
            return true;
        }

        
        int negamax(uint16_t me, uint16_t opp) {
            if (wins(opp)) return -1;
            if (dead_draw(me, opp)) return 0;

            uint16_t taken = me | opp;
            if (taken == 0xFFFF) return 0;

            uint32_t key = (uint32_t(me) << 16) | opp;
            auto found = memo.find(key);
            if (found != memo.end()) return found->second;

            int best = -1;
            for (int cell = 0; cell < 16; ++cell) {
                uint16_t bit = uint16_t(1u << cell);
                if (taken & bit) continue;

                int score = -negamax(opp, uint16_t(me | bit));
                if (score > best) best = score;
                if (best == 1) break; 
            }

            memo[key] = best;
            return best;
        }

       
        int count_traps(uint16_t me, uint16_t opp) {
            int traps = 0;
            for (int cell = 0; cell < 16; ++cell) {
                uint16_t bit = uint16_t(1u << cell);
                if ((me | opp) & bit) continue;
                if (negamax(me, uint16_t(opp | bit)) == 1) ++traps;
            }
            return traps;
        }

    public:
        FourSmartPlayer(const std::string& name, char symbol)
            : Player<char>(name, symbol, PlayerType::AI) {}

        std::optional<Move<char>> find_best_move(const Board<char>& board) {
            const char symbol = get_symbol();
            const auto grid = board.get_display_matrix();

            uint16_t me = 0, opp = 0;
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c) {
                    uint16_t bit = uint16_t(1u << (r * 4 + c));
                    if (grid[r][c] == symbol) me |= bit;
                    else if (grid[r][c] != ' ') opp |= bit;
                }

            int pieces = 16 - int(board.get_valid_moves(symbol).size());
            if (pieces < 4) {
                for (int cell : { 5, 10, 6, 9, 0, 15, 3, 12 })
                    if (!((me | opp) & (1u << cell)))
                        return Move<char>(cell / 4, cell % 4, symbol);
            }

            std::optional<Move<char>> best_move;
            int best_score = -2, best_traps = -1;

            for (const auto& move : board.get_valid_moves(symbol)) {
                uint16_t after = uint16_t(me | (1u << (move.get_x() * 4 + move.get_y())));
                if (wins(after)) return move; 

                int score = -negamax(opp, after);
                if (score < best_score) continue;

                int traps = count_traps(after, opp);
                if (score > best_score || traps > best_traps) {
                    best_score = score;
                    best_traps = traps;
                    best_move = move;
                }
            }
            return best_move;
        }

        std::optional<Move<char>> get_move(const Board<char>& board) {
            return find_best_move(board);
        }

        std::optional<Move<char>> choose_move() override {
            const Board<char>* board = get_board_ptr();
            if (!board) return std::nullopt;
            return get_move(*board);
        }
    };
}