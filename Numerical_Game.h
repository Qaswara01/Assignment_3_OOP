#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <iostream>
using namespace std;

class Num_Board :public bgf::Board<int>{
    private:
     bool used[10];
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
 bool is_win(const  bgf::Player<int>& player)const override {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == 0 && board[i][1] == 0&& board[i][2] == 0) ||
            (board[0][i] == 0 && board[1][i] == 0 && board[2][i] == 0)) {
            return false;
        }
    }
    if (
      (board[1][1] + board[1][2] + board[1][0] == 15) ||
        (board[2][1] + board[2][2] + board[2][0] == 15)
        || (board[0][1] + board[0][2] + board[0][0] == 15) ||
        (board[1][1] + board[2][1] + board[0][1] == 15) ||
        (board[1][2] + board[2][2] + board[0][2] == 15) || (board[1][0] + board[2][0] + board[0][0] == 15) || (board[1][1] + board[2][2] + board[0][0] == 15)||
        (board[1][1] + board[2][0] + board[0][2] == 15))
        return 1;
    else  return false;

};


 bool is_draw(const  bgf::Player<int>& player) const override {
    if(!is_win(player)){
        for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            
            if (board[i][j])continue;
            else return false;

            
        }
            }
        return true;
        
    }
 };
      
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
            else{
                players[i] = make_shared< bgf::RandomPlayer<int>>(name, symbol);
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
