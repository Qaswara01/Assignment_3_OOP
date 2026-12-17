#include "SUS.h"
#include <iostream>
#include <limits>

SUSBoard::SUSBoard(char p1, char p2)
    : bgf::Board<char>(3, 3, BLANK), player1_choice(p1), player2_choice(p2) {

}

int SUSBoard::count_sus(int x , int y , char symbol )const{
    int total = 0;
    for (int r=0;  r < 3 ;r++){
        if(board[r][0]=='S' && board[r][1]=='U' && board[r][2]=='S') //for rows
        total++;
    }
        for(int c =0 ; c<3 ; c++){
            if(board[0][c]=='S' && board[1][c]=='U' && board[2][c]=='S') //for columns
            total++;
        }
        if (board[0][0]=='S' && board[1][1]=='U' && board[2][2]=='S') total++; // for diagonals


        if (board[0][2]== 'S' && board[1][1]=='U' && board[2][0]=='S') total++; // for diagonals
        return total ;
        


}
bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym != 'S' && sym != 'U') {
        return false; // Invalid symbol
    }
    int before = count_sus(0, 0, sym);
    board[x][y] = sym;
    int gained = count_sus(0, 0, sym) - before;
    ++n_moves;
    if (n_moves % 2 == 1) {
        score_player1 += gained;
    } else {
        score_player2 += gained;
    } 

return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();   
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }
    char removed_symbol = board[x][y];
    int before = count_sus(0, 0, removed_symbol);
    board[x][y] = BLANK;
    --n_moves;
    int lost = before - count_sus(0, 0, removed_symbol);
    if (n_moves % 2 == 1) {
        score_player1 -= lost;
    } else {
        score_player2 -= lost;
    }
    return true;
}
bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false; 
    }
    int my_score = get_score_symbol(player.get_symbol());
    int opp_score = (score_player1 + score_player2) - my_score;
    return my_score > opp_score;
}
bool SUSBoard:: is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false; 
    }
    int my_score = get_score_symbol(player.get_symbol());
    int opp_score = (score_player1 + score_player2) - my_score;
    return my_score < opp_score;
}
bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false; 
    }
    int my_score = get_score_symbol(player.get_symbol());
    int opp_score = (score_player1 + score_player2) - my_score;
    return my_score == opp_score;
}
std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    valid_moves.reserve(9-n_moves); // Reserve space for remaining moves
    
        
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < columns; ++y) {
                if (board[x][y] == BLANK) {
                    valid_moves.emplace_back(x, y, symbol);
                }
            }
        } 
    return valid_moves;
}
int SUSBoard::get_score_symbol(char symbol) const {
    if (symbol == player1_choice) {
        return score_player1;
    } else if (symbol == player2_choice) {
        return score_player2;
    }
    return 0; 
}

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}
std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        
         if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } 
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<SUSSmartAI>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };
    return { create_player("Player 1", 'S'), create_player("Player 2", 'U') };
}
std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter your move (row (0-2) and column (0-2)): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers for row (0-2) and column (0-2): ";
    }
   
    return bgf::Move<char>(x, y, player.get_symbol());
}

    std::optional<bgf::Move<char>> SUSSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) {
        return std::nullopt;
    }
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if(!sim_board) {
        return std::nullopt;
    }
    char ai_symbol = this->get_symbol();
    char human_symbol = opponent_symbol(ai_symbol);
    std::vector<bgf::Move<char>> valid_moves = sim_board->get_valid_moves(ai_symbol);
    if (valid_moves.empty()) {
        return std::nullopt;
    }
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    for(const auto& move : valid_moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, ai_symbol, human_symbol);
        sim_board->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
int SUSSmartAI::minimax(bgf::Board<char>& sim_board, int depth, bool isMaximizing, char ai_symbol, char human_symbol) const {
    if (sim_board.get_n_moves() == 9) {
        const auto*sus_board = dynamic_cast<const SUSBoard*>(&sim_board);
        if(!sus_board) {
        return 0;
        }
        return sus_board->get_score_symbol(ai_symbol) - sus_board->get_score_symbol(human_symbol);
    }
    if (isMaximizing) {
        int best_score = std::numeric_limits<int>::min();
        std::vector<bgf::Move<char>> valid_moves = sim_board.get_valid_moves(ai_symbol);
        for(const auto& move : valid_moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, false, ai_symbol, human_symbol);
            sim_board.undo_move(move);
            best_score = std::max(score, best_score);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        std::vector<bgf::Move<char>> valid_moves = sim_board.get_valid_moves(human_symbol);
        for(const auto& move : valid_moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, depth + 1, true, ai_symbol, human_symbol);
            sim_board.undo_move(move);
            best_score = std::min(score, best_score);
        }
        return best_score;
    }
}
    
