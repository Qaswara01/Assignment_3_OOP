#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <iostream>
using namespace std;

class Num_Board :public bgf::Board<int>{
    private:
     bool used[10];
     
     bool has_line_15() const {
        static const int lines[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };
        for (const auto& l : lines) {
            int a = board[l[0][0]][l[0][1]];
            int b = board[l[1][0]][l[1][1]];
            int c = board[l[2][0]][l[2][1]];
            if (a != 0 && b != 0 && c != 0 && a + b + c == 15)
                return true;
        }
        return false;
    }
    public:
     Num_Board(): bgf::Board<int>(3,3,0){
        for(int i = 0; i< 10;i++ ){
            used[i] = false;
        }
     }
     bool update_board(const bgf::Move<int>& move) override{
        int x = move.get_x();
        int y = move.get_y();
        int num = move.get_symbol();
        
        if(!in_bounds(x,y)) return false;
        if(board[x][y] != 0) return false;
        if(num < 1 || num > 9) return false;
        if(used[num]) return false;

        bool odd_turn = (n_moves % 2 == 0);
        if(odd_turn != (num % 2 == 1)) return false;
        
        board[x][y] = num;
        used[num] = true;
        ++n_moves;
        return true;
     }
     vector<bgf::Move<int>> get_valid_moves(int symbol) const override {
        vector<bgf::Move<int>> moves;
        int start = (symbol == 1)? 1 : 2;
        for(int i = 0; i < 3; i++){
            for(int j = 0; j < 3; j++){
                for(int b = start; b <= 9; b+= 2){
                    if(!used[b] && board[i][j] == 0){
                        moves.push_back(bgf::Move<int>(i,j,b));
                    }
                }
            }
        } 
        return moves;
      }
      bool undo_move(const bgf::Move<int>& move) override {
         int x = move.get_x(), y = move.get_y(), num = move.get_symbol();
         if (!in_bounds(x, y) || board[x][y] != num) return false;
         board[x][y] = 0;
         used[num] = false;
         --n_moves;
        return true;
        }

      std::unique_ptr<bgf::Board<int>> clone() const override {
        return std::make_unique<Num_Board>(*this);   
        } 
        

    bool is_win(const bgf::Player<int>& player) const override{
        bool last_was_p1 =(n_moves % 2 == 1);
        bool asked_is_p1 =(player.get_symbol() == 1);
        return has_line_15() && (last_was_p1 == asked_is_p1);
    }
    bool is_draw(const bgf::Player<int>&) const override{
        return n_moves == 9 && !has_line_15();
    }
 
 };
      
class Num_MinimaxPlayer : public bgf::Player<int> {
private:
    int max_depth;

    int minimax(bgf::Board<int>& b, int depth, bool ai_to_move, int alpha, int beta) const {
        int who = ai_to_move ? symbol : 3 - symbol;
        auto moves = b.get_valid_moves(who);
        if (moves.empty() || depth >= max_depth) return 0;   // draw or search limit

        bgf::Player<int> probe("probe", who, bgf::PlayerType::AI);

        if (ai_to_move) {
            int best = numeric_limits<int>::min();
            for (const auto& m : moves) {
                b.update_board(m);
                int score = b.is_win(probe) ? 100 - depth
                                            : minimax(b, depth + 1, false, alpha, beta);
                b.undo_move(m);
                best = max(best, score);
                alpha = max(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        } else {
            int best = numeric_limits<int>::max();
            for (const auto& m : moves) {
                b.update_board(m);
                int score = b.is_win(probe) ? depth - 100
                                            : minimax(b, depth + 1, true, alpha, beta);
                b.undo_move(m);
                best = min(best, score);
                beta = min(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }
    }

public:
    Num_MinimaxPlayer(string name, int symbol, int depth = 4)
        : bgf::Player<int>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {}

    optional<bgf::Move<int>> choose_move() override {
        const bgf::Board<int>* real = get_board_ptr();
        if (!real) return nullopt;

        auto sim = real->clone();
        if (!sim) return nullopt;

        auto candidates = sim->get_valid_moves(symbol);
        if (candidates.empty()) return nullopt;

        bgf::Player<int> probe("probe", symbol, bgf::PlayerType::AI);
        int best_score = numeric_limits<int>::min();
        optional<bgf::Move<int>> best_move = nullopt;

        for (const auto& m : candidates) {
            sim->update_board(m);
            int score = sim->is_win(probe) ? 100       // immediate win
                                           : minimax(*sim, 1, false,
                                                     numeric_limits<int>::min(),
                                                     numeric_limits<int>::max());
            sim->undo_move(m);
            if (score > best_score) { best_score = score; best_move = m; }
        }
        return best_move;
    }
};


class Num_UI : public bgf::ConsoleUI<int>{
    public:
     Num_UI(): bgf::ConsoleUI<int>(3){}
     void display_board_matrix(const vector<vector<int>>& matrix)const override{
        cout << "\n     0   1   2\n    ------------\n";
        for(int i = 0; i < 3;i++){
            cout << ' ' << i <<" |";
            for(int j = 0; j<3; j++){
                if(matrix[i][j] == 0) cout << " . |";
                else cout << " " << matrix[i][j] << " |";
            }
            cout << "\n    ------------\n";
        }
        cout << endl;
     }
     array<shared_ptr<bgf::Player<int>>,2> setup_players() override{
        array<shared_ptr<bgf::Player<int>>, 2> players;
        const char* labels[2] = {"Player 1(odd numbers)", "Player 2 (even numbers)"};
        for(int i = 0; i < 2; i++){
            string name = prompt_player_name(labels[i]);
            bgf::PlayerType type = prompt_player_type(labels[i]);
            int symbol = i + 1;
            if(type == bgf::PlayerType::HUMAN){
                players[i] = make_shared<bgf::Player<int>>(name,symbol, type);
            }
            else if (type == bgf::PlayerType::AI) {
                players[i] = make_shared<Num_MinimaxPlayer>(name, symbol);
            }
            else {
                players[i] = make_shared<bgf::RandomPlayer<int>>(name, symbol);
            }
        }
        return players;
     }

     optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override{
        cout << player.get_name() << " , your allowed numbers are: "
        <<( (player.get_symbol() == 1)? "1, 3, 5, 7, 9\n" : "2, 4, 6, 8 \n");
        int row, column, num;
        cout << "Enter row, column, num : ";
        if(!(cin >> row >> column >> num)){
            cin.clear();
            cin.ignore(numeric_limits<std::streamsize>::max(), '\n');
            return nullopt;
        }
        return bgf::Move<int>(row, column, num);
     }
};
