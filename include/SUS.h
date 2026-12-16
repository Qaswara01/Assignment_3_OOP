#pragma once 
#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional> 
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int score_player1 = 0;
    int score_player2 = 0;
    char  player1_choice = 'S';
    char  player2_choice = 'U';
    int count_sus(int x , int y , char symbol) const;


public:
    SUSBoard(  char  p1  = 'S', char  p2 = 'U');
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int get_score_symbol(char symbol) const;
};
 class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
 SUSConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;    
};
class SUSSmartAI : public bgf::Player<char> {
private:
char opponent_symbol(char symbol) const {
        return (symbol == 'S') ? 'U' : 'S';
    }
    int minimax(bgf::Board<char>& sim_board, int depth, bool isMaximizing, char ai_symbol, char human_symbol) const;
    public: 
    SUSSmartAI(std::string name, char symbol) : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override;
};
