#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <memory> 

class Num_Board : public bgf::Board<int> {
private:
    bool used[10];

    bool has_line_15() const;

public:
    Num_Board();

    bool update_board(const bgf::Move<int>& move) override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
    bool undo_move(const bgf::Move<int>& move) override;
    std::unique_ptr<bgf::Board<int>> clone() const override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>&) const override;
};

class Num_MinimaxPlayer : public bgf::Player<int> {
private:
    int max_depth;

    int minimax(bgf::Board<int>& b, int depth, bool ai_to_move, int alpha, int beta) const;

public:
    Num_MinimaxPlayer(std::string name, int symbol, int depth = 4);

    std::optional<bgf::Move<int>> choose_move() override;
};

class Num_UI : public bgf::ConsoleUI<int> {
public:
    Num_UI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
