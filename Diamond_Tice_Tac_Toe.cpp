#include "Diamond_Tice_Tac_Toe.h"
#include <iostream>
#include<algorithm>
#include <limits>
#include<cmath>
#include<string>

using namespace std;

DiamondBoard::DiamondBoard()
	: bgf::Board<char>(7, 7, Empty) {
}
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    
        if ( abs(x-3)+abs(y-3)>3 || board[x][y] != Empty ) {
        return false;
       }
    

    board[x][y] = sym;
    ++n_moves;
    return true;
}
    bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (abs(x-3)+abs(y-3)>3 || board[x][y] == Empty   ) {
        return false;
    }

    board[x][y] = Empty;
    --n_moves;
    return true;
}
    bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
        char s = player.get_symbol();
       
        bool Maxh3=false, Maxh4=false, Maxd3=false, Maxd4=false, Maxv3=false, Maxv4=false;
        
        for(int i=0; i<7;++i){
            for(int j=0; j<7; ++j){ 
              if(abs(i-3)+abs(j-3)>3|| board[i][j]!=s){continue;}
                int h=0;
                while(j+h<7 &&  board[i][j+h]==s){++h;}
                    if(h==3){ Maxh3=true;}
                if(h==4){Maxh4=true;}
                    
                int d1=0,  d2=0;
                while(i+d1<7 && j+d1<7 && board[i+d1][j+d1]==s){++d1;}
                
                while(i+d2<7 && j-d2>=0 && board[i+d2][j-d2]==s){ ++d2;}
                
                if(d1==3||d2==3){Maxd3=true;}
                
                if(d1==4||d2==4){  Maxd4=true;}
                    
                int v=0; 
                while(i+v<7 && board[i+v][j]==s){++v;}
                if(v==3){Maxv3=true;}
                if(v==4){Maxv4=true;}


            }
        }
        return(Maxh3 && (Maxv4||Maxd4 ))|| (Maxd3 && (Maxh4||Maxv4)) || (Maxd4 && (Maxh3||Maxv3)) || (Maxh4 && (Maxv3 || Maxd3)) || (Maxv3 && (Maxd4 || Maxh4)) || (Maxv4 && (Maxd3||Maxh3));

        
}
    bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
        return n_moves == 25 && !is_win(player);
    }
    unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
        return make_unique<DiamondBoard>(*this);
    }

    vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
        vector<bgf::Move<char>> moves;
        moves.reserve(25 - n_moves);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == Empty && abs(i-3)+abs(j-3)<=3) {
                    moves.emplace_back(i, j, symbol);
                }
            }
        }
        return moves;
    }
    vector<vector<char>>DiamondBoard:: get_display_matrix() const{
        vector < vector<char>> b(7, vector<char>(7, ' '));

        for (int i = 0; i < 7; ++i) {
            for (int j=0; j < 7; ++j) {
                if (abs(i-3)+abs(j-3)<=3) {
                   b[i][j]=(board[i][j]!=Empty)?board[i][j] : ' ';
            }
            else{
                b[i][j] = Blocked ;
            }

        }
       
    }
     return b;

 }
  DiamondMinimaxPlayer::DiamondMinimaxPlayer(string name, char symbol)
        : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
    }
    char DiamondMinimaxPlayer::opponent_symbol() const {
        return (this->symbol == 'X') ? 'O' : 'X';
    }

    int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

        if (sim_board.is_win(self_probe)) return 10 - depth;
        if (sim_board.is_win(opp_probe)) return depth - 10;
        if (sim_board.is_draw(self_probe)) return 0;

        if (depth >= 3) return 0 ;
        if (is_maximizing) {
          int best_score = numeric_limits<int>::min();
            for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
                sim_board.update_board(move);
                best_score = max(best_score, minimax(sim_board, depth + 1, false));
                sim_board.undo_move(move);
            }
            return best_score;
        }
        else {
            int best_score = numeric_limits<int>::max();
            for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
                sim_board.update_board(move);
                best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
                sim_board.undo_move(move);
            }
            return best_score;
        }
    }

    optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
        const bgf::Board<char>* board = this->get_board_ptr();
        if (!board) return nullopt;

        unique_ptr<bgf::Board<char>> sim_board = board->clone();
        if (!sim_board) return nullopt;

        vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
        if (candidates.empty()) return nullopt;

        int best_score = numeric_limits<int>::min();
        optional<bgf::Move<char>> best_move = nullopt;

        for (const auto& move : candidates) {
            sim_board->update_board(move);
            int score = minimax(*sim_board, 0, false);
            sim_board->undo_move(move);

            if (score > best_score) {
                best_score = score;
                best_move = move;
            }
        }

        return best_move;
    }
    DiamondConsoleUI::DiamondConsoleUI()
        : bgf::ConsoleUI<char>(3) {
    }
  void DiamondConsoleUI :: display_board_matrix(const vector<vector<char>>& matrix) const  {
            if (matrix.empty() || matrix[0].empty()) return;

            int rows = static_cast<int>(matrix.size());
            int cols = static_cast<int>(matrix[0].size());

            cout << "\n    ";
            for (int j = 0; j < cols; ++j)
                cout << setw(cell_width + 1) << j;
            cout << "\n   " << string((cell_width + 2) * cols, '-') << "\n";

            for (int i = 0; i < rows; ++i) {
                cout << std::setw(2) << i << " |";
                for (int j = 0; j < cols; ++j)
                    cout << setw(cell_width) << matrix[i][j] << " |";
                cout << "\n   " << string((cell_width + 2) * cols, '-') << "\n";
            }
            cout << endl;
        }

    array<shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
        auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
            string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<DiamondMinimaxPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
            };

        return {
            create_player("Player X", 'X'),
            create_player("Player O", 'O')
        };
    }

    optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
        int x, y;
        cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter x and y (0 to 6): ";

        while (!(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            cout << "Invalid input. Please enter two numbers between 0 and 6: ";
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }

