#include "Memory_Tice-tac-toe.h"
#include <iostream>
#include<algorithm>
#include <limits>
using namespace std;
Tice_tac_toeBoard::Tice_tac_toeBoard()
	: bgf::Board<char>(3, 3, Empty) {
}
bool Tice_tac_toeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != Empty) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}
    bool Tice_tac_toeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == Empty) {
        return false;
    }

    board[x][y] = Empty;
    --n_moves;
    return true;
}
    bool Tice_tac_toeBoard::is_win(const bgf::Player<char>& player) const {
        char s = player.get_symbol();

        for (int i = 0; i < 3; ++i) {
            if ((board[i][0] == s && board[i][1] == s && board[i][2] == s ) ||
                (board[0][i] == s && board[1][i] == s && board[2][i] == s )) {
                return true;
            }
        }

        return (board[0][0] == s && board[1][1] == s && board[2][2] == s ) ||
            (board[0][2] == s && board[1][1] == s && board[2][0] == s );
    }
    bool Tice_tac_toeBoard::is_draw(const bgf::Player<char>& player) const {
        return n_moves == 9 && !is_win(player);
    }
    unique_ptr<bgf::Board<char>> Tice_tac_toeBoard::clone() const {
        return make_unique<Tice_tac_toeBoard>(*this);
    }

    vector<bgf::Move<char>> Tice_tac_toeBoard::get_valid_moves(char symbol) const {
        vector<bgf::Move<char>> moves;
        moves.reserve(9 - n_moves);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == Empty) {
                    moves.emplace_back(i, j, symbol);
                }
            }
        }
        return moves;
    }
    vector<vector<char>>Tice_tac_toeBoard:: get_display_matrix() const{
        vector < vector<char>> b(3, vector<char>(3, ' '));

        for (int i = 0; i < 3; ++i) {
            for (int j=0; j < 3; ++j) {
                if (board[i][j] != Empty) {
                    b[i][j] = '?';
                }
            }
        }
        return b;
    }
    Tice_tac_toeMinimaxPlayer::Tice_tac_toeMinimaxPlayer(string name, char symbol)
        : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
    }
    char Tice_tac_toeMinimaxPlayer::opponent_symbol() const {
        return (this->symbol == 'X') ? 'O' : 'X';
    }

    int Tice_tac_toeMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

        if (sim_board.is_win(self_probe)) return 10 - depth;
        if (sim_board.is_win(opp_probe)) return depth - 10;
        if (sim_board.is_draw(self_probe)) return 0;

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
                best_score = min(best_score, minimax(sim_board, depth + 1, true));
                sim_board.undo_move(move);
            }
            return best_score;
        }
    }

    optional<bgf::Move<char>> Tice_tac_toeMinimaxPlayer::choose_move() {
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

   

    Tice_tac_toeConsoleUI::Tice_tac_toeConsoleUI()
        : bgf::ConsoleUI<char>(3) {
    }

    array<shared_ptr<bgf::Player<char>>, 2> Tice_tac_toeConsoleUI::setup_players() {
        auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
            string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
            case bgf::PlayerType::RANDOM:
                return make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return make_shared<Tice_tac_toeMinimaxPlayer>(name, symbol);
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

    optional<bgf::Move<char>> Tice_tac_toeConsoleUI::get_human_move(const bgf::Player<char>& player) {
        int x, y;
        cout << "\n" << player.get_name() << " (" << player.get_symbol()
            << "), enter x and y (0 to 2): ";

        while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            cout << "Invalid input. Please enter two numbers between 0 and 2: ";
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }

    
         

    
          
       

    

