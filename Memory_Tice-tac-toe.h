#pragma once
#include"BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
class Tice_tac_toeBoard : public bgf::Board<char> {
private:
	static constexpr char Empty = ' ';
public:
	Tice_tac_toeBoard();
	bool update_board(const bgf::Move<char>& move) override;
	bool undo_move(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
        
    
};

class Tice_tac_toeMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    Tice_tac_toeMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class Tice_tac_toeConsoleUI : public bgf::ConsoleUI<char> {
public:
    Tice_tac_toeConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional < bgf::Move < char>>get_human_move(const bgf::Player<char>& player) override;
};




