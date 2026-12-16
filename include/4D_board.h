#pragma once
#include "BoardGame_Framework.h"
#include <cstdlib>
#include <algorithm>
#include <random>
#include <iostream>
#include <vector>
using namespace std;

class New_Board : public bgf::Board <char>{
    public:
    New_Board() : bgf::Board<char>(4, 4, '.'){
        board[0] = {'O', 'X', 'O', 'X'};
        board[3] = {'X', 'O', 'X', 'O'}; 
    }


     bool update_board(const bgf::Move<char>& move) override{

        if(!(move.has_origin())) return false;
        auto [from_X, from_Y] = *move.get_origin();
        int to_X = move.get_x();
        int to_Y = move.get_y();
        if (!in_bounds(to_X, to_Y) || !in_bounds(from_X, from_Y)) return false;
        if(board[from_X][from_Y] != move.get_symbol()) return false;
        if(board[to_X][to_Y] != '.') return false;
        if((abs(to_X - from_X) + abs(to_Y - from_Y)) != 1) return false;

        board[to_X][to_Y] = move.get_symbol();
        board[from_X][from_Y] = '.';
        ++n_moves;
        return true;
     }
       
    bool undo_move(const bgf::Move<char>& move) override {
        if (!move.has_origin()) return false;
        auto [fromX, fromY] = *move.get_origin();
        board[fromX][fromY] = move.get_symbol();
        board[move.get_x()][move.get_y()] ='.';
        n_moves--;
        return true;
    }
     

     bool is_win(const bgf::Player<char>& player) const override{
        char s = player.get_symbol();
        const int dirs[4][2]= {{0,1}, {1,0}, {1,1}, {1,-1}};
        
        for(int r = 0; r <=3; r++){
            for(int c = 0; c <= 3; c++){
                if(board[r][c] != s) continue;
                for(const auto& d : dirs){
                    int dr = d[0], dc = d[1];
                    
                    if(!(in_bounds(r + (2 * dr), c + (2 * dc)))) continue;
                    if(board[r + dr][c +dc] == s
                      && board[r + (2 * dr)][c + (2 * dc)] == s) return true;
                }
            }
        }
        return false;
     }
     
 
     bool is_draw(const bgf::Player<char>& player) const override{
        if(n_moves >= 100) return true;
        char opponent = ((player.get_symbol() == 'X')? 'O' : 'X');
        return get_valid_moves(opponent).empty();
     }


     vector<bgf::Move<char>> get_valid_moves(char symbol) const override{
        vector<bgf::Move<char>> moves;
        const int dirs[4][2] = {{0,1}, {0,-1}, {1,0}, {-1,0}};
        for(int r = 0; r <= 3; r++){
            for(int c = 0; c <= 3; c++){
                if(board[r][c] != symbol) continue;
                for(const auto& d : dirs){
                    int toR = r + d[0], toC = c + d[1];
                    if(in_bounds(toR, toC) && (board[toR][toC] == '.'))
                    moves.emplace_back(toR, toC, symbol, r, c);
                }
            }
        }
        return moves;
     }


    std::unique_ptr<bgf::Board<char>> clone() const override {
        return std::make_unique<New_Board>(*this);
    }
};

class AIPlayer : public bgf::Player<char> {
    static constexpr int DEPTH = 6;
    static constexpr int WIN = 10000;
    static constexpr int INF = 1000000;
    std::mt19937 rng{ std::random_device{}() };

    static char other(char s) { return s == 'X' ? 'O' : 'X'; }

    static int evaluate(const bgf::Board<char>& b, char me) {
        const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
        int score = 0;
        for (int r = 0; r < b.get_rows(); r++)
            for (int c = 0; c < b.get_columns(); c++)
                for (const auto& d : dirs) {
                    if (!b.in_bounds(r + 2 * d[0], c + 2 * d[1])) continue;
                    int mine = 0, theirs = 0, empty = 0;
                    for (int k = 0; k < 3; k++) {
                        char cell = b.get_cell(r + k * d[0], c + k * d[1]);
                        if (cell == me) mine++;
                        else if (cell == other(me)) theirs++;
                        else empty++;
                    }
                    if (mine == 2 && empty == 1) score += 10;
                    if (theirs == 2 && empty == 1) score -= 10;
                }
        return score;
    }

    int score_move(bgf::Board<char>& b, const bgf::Move<char>& move,
                   int depth, int alpha, int beta) {
        char me = move.get_symbol();
        bgf::Player<char> mover("", me, bgf::PlayerType::AI);
        b.update_board(move);

        int score;
        if (b.is_win(mover)) score = WIN + depth;  
        else if (b.is_draw(mover)) score = 0;
        else if (depth == 1) score = evaluate(b, me);
        else {
            
            int best = -INF;
            int a = -beta;
            for (const auto& reply : b.get_valid_moves(other(me))) {
                best = std::max(best, score_move(b, reply, depth - 1, a, -alpha));
                a = std::max(a, best);
                if (a >= -alpha) break;           
            }
            score = -best;
        }

        b.undo_move(move);
        return score;
    }

public:
    AIPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        if (!boardPtr) return std::nullopt;
        auto copy = boardPtr->clone(); 
        if (!copy) return std::nullopt;

        int best = -INF;
        std::vector<bgf::Move<char>> choices;
        for (const auto& move : copy->get_valid_moves(symbol)) {
            int alpha = choices.empty() ? -INF : best - 1;
            int score = score_move(*copy, move, DEPTH, alpha, INF);
            if (score > best) { best = score; choices.clear(); }
            if (score == best) choices.push_back(move);
        }
        if (choices.empty()) return std::nullopt;

        std::uniform_int_distribution<size_t> pick(0, choices.size() - 1);
        return choices[pick(rng)];
    }
};



class New_UI : public bgf::ConsoleUI<char>{
    shared_ptr<bgf::Player<char>> create_player(const string& label, char symbol){
        string name = prompt_player_name(label);
        switch (prompt_player_type(label))
        {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            break;
        case bgf::PlayerType::AI:
            return make_shared<AIPlayer>(name, symbol);
        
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
        cout << player.get_name() << " (" << player.get_symbol() << "), enter from_row from_column to_row to_column: ";
        int fr,fc,tr,tc;
        bool ok = static_cast<bool>(cin >> fr >> fc >> tr >> tc);
        if(cin.eof() &&  !ok) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if(!ok) return nullopt;
        return bgf::Move<char>(tr, tc, player.get_symbol(), fr, fc);
 
     }
};
