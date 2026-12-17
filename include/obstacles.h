#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>


class obs_Board : public bgf::Board<char> {
private:
    std::mt19937 rng{ std::random_device{}() };

    std::vector<std::pair<int, int>> empty_cells() const;
    void add_obstacles(int count);
    bool has_four_symbols(char symbol) const;

public:
    obs_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};


class New_AI : public bgf::Player<char> {
private:
    using Grid = std::vector<std::vector<char>>;

    static constexpr int N = 6;
    static constexpr int L = 4;
    static constexpr int WIN_SCORE = 100000;
    static constexpr char BLANK = '.';
    static constexpr char OBSTACLE = '#';

    char opponent;
    int depth;

    static bool wins_at(const Grid& g, int x, int y);
    static int evaluate(const Grid& g, char me, char opp);
    static std::vector<std::pair<int, int>> ordered_moves(const Grid& g);
    int negamax(Grid& g, int d, int alpha, int beta, char cur, char other) const;

public:
    New_AI(std::string name, char symbol, char opponent_symbol = '\0', int search_depth = 4);

    std::optional<bgf::Move<char>> choose_move() override;
};


class ObstaclesUI : public bgf::ConsoleUI<char> {
public:
    ObstaclesUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
