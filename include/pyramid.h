#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <algorithm>
#include <random>
#include <iostream>
#include <cstdlib>
using namespace std;

class New_Board :public bgf::Board<char>{
    public:
    New_Board() : bgf::Board<char>(3, 5, '.'){
        for(int x = 0; x < rows; x++){
            for(int y = 0; y < columns; y++){
                if(abs(y-2) > x) board[x][y] = ' ';
            }
        }
    }

    bool update_board(const bgf::Move<char>& move) override{
        int x = move.get_x(), y = move.get_y();
        if(!(in_bounds(x,y)) || board[x][y] != '.') return false;
        board[x][y] = move.get_symbol();
        ++n_moves;
        return true;
    }


    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x(), y = move.get_y();
        if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;
        board[x][y] = '.';
        --n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player)const override{
        static const int lines[7][3][2] = {
            {{1,1}, {1,2}, {1,3}},
            {{2,0}, {2,1}, {2,2}},
            {{2,1}, {2,2}, {2,3}},
            {{2,2}, {2,3}, {2,4}},
            {{0,2}, {1,2}, {2,2}},
            {{0,2}, {1,1}, {2,0}},
            {{0,2}, {1,3}, {2,4}}
        };
        char s = player.get_symbol();
        for(const auto& line : lines){
            if(board[line[0][0]][line[0][1]] == s &&
               board[line[1][0]][line[1][1]] == s &&
               board[line[2][0]][line[2][1]] == s)
               return true;
        }
        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override{
        return n_moves == 9 && !is_win(player);
    }

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override{
        vector<bgf::Move<char>> moves;
        for(int x = 0; x < rows; x++){
            for(int y = 0; y < columns; y++){
                if(board[x][y] == '.') moves.emplace_back(x, y, symbol);
            }
        }
        return moves;
    }


    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<New_Board>(*this);
    }
};


class PyramidAI : public bgf::Player<char> {
public:
    PyramidAI(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr) return std::nullopt;
        auto copy = boardPtr->clone();  

        std::optional<bgf::Move<char>> best;
        int best_score = -1000;
        for (const auto& move : copy->get_valid_moves(symbol)) {
            int score = evaluate(*copy, move);
            if (score > best_score) {
                best_score = score;
                best = move;
            }
        }
        return best;
    }

private:
   
    static int evaluate(bgf::Board<char>& b, const bgf::Move<char>& move) {
        char me = move.get_symbol();
        char other = (me == 'X') ? 'O' : 'X';
        bgf::Player<char> mover("", me, bgf::PlayerType::AI);

        b.update_board(move);
        int score = 0; 
        if (b.is_win(mover)) {
            score = 10 - b.get_n_moves();  
        }
        else if (!b.is_draw(mover)) {
            int best_reply = -1000;
            for (const auto& reply : b.get_valid_moves(other))
                best_reply = std::max(best_reply, evaluate(b, reply));
            score = -best_reply;
        }
        b.undo_move(move);
        return score;
    }
};


class New_UI : public bgf::ConsoleUI<char>{
    shared_ptr<bgf::Player<char>> create_player(const string label, char symbol){
        string name = prompt_player_name(label);
        switch (prompt_player_type(label))
        {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            break;
        case bgf::PlayerType::AI:
            return make_shared<PyramidAI>(name, symbol);
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            break;
        }
    }
    public:
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override{
        auto first = create_player("Player X", 'X');
        auto second = create_player("Player O", 'O');
        return {first, second};
    }

    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override{
        int x, y;
        cout << player.get_name() << " (" << player.get_symbol() << ") enter row and column: ";
        if(!(cin >> x >> y)){
            if(cin.eof()) exit(0);
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;
        }
        return bgf::Move<char>(x,y,player.get_symbol());
    }
    

};
