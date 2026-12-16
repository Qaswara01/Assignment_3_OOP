#pragma once 
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInRowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int WIN_COUNT = 4;
    bool has_four_from(int start_row, int start_col, int delta_row, int delta_col, char symbol) const;
    int find_lowest_empty_row(int col) const;
    public:
    FourInRowBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInRowSmartAI : public bgf::Player<char> {
private:
static constexpr int MAX_DEPTH = 6; // Limit depth for performance
    char opponent_symbol() const;
    int evaluate_window(const std::array<char,4>&window)const;
    int score_position(const bgf::Board<char>&b)const;
    bool is_terminal(const bgf::Board<char>&b , int&terminal_score , int depth)const;
    int alpha_beta(bgf::Board<char>&sim_board , int depth , int alpha , int beta , bool maximizingPlayer)const;
public:
FourInRowSmartAI(std::string name, char symbol) ;
std::optional<bgf::Move<char>> choose_move() override; 
};

class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;    
};

   
