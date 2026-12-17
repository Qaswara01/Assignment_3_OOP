#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

class fourD_Board : public bgf::Board<char> {
public:
    fourD_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class AIPlayer : public bgf::Player<char> {
    static constexpr int DEPTH = 6;
    static constexpr int WIN = 10000;
    static constexpr int INF = 1000000;

    std::mt19937 rng{ std::random_device{}() };

    static char other(char s);
    static int evaluate(const bgf::Board<char>& b, char me);

    int score_move(bgf::Board<char>& b, const bgf::Move<char>& move,
                   int depth, int alpha, int beta);

public:
    AIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class fourD_UI : public bgf::ConsoleUI<char> {
    std::shared_ptr<bgf::Player<char>> create_player(const std::string& label, char symbol);

public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
