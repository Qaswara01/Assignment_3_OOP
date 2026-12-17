#include "FourInRow.h"
#include <iostream>
#include <limits>
#include <algorithm>

FourInRowBoard::FourInRowBoard() : bgf::Board<char>(6, 7, BLANK) {}
int FourInRowBoard::find_lowest_empty_row(int col) const {
   if (col < 0 || col >= columns) {
        return -1; // Invalid column
    }
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][col] == BLANK) {
            return row;
        }
    }
    return -1; // Column is full
}
bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();
    int row = find_lowest_empty_row(col);
    if (row == -1 ) {
        return false; // Invalid move
    }
    board[row][col] = sym;
    ++n_moves;
    return true;
}
bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) {
        return false; // Invalid column
    }
    int target_row = move.get_x();
    if(in_bounds(target_row, col) && board[target_row][col] != BLANK) {
        board[target_row][col] = BLANK;
        --n_moves;
        return true;
    }
    for(int row = 0; row < rows; ++row) {
        if (board[row][col] != BLANK) {
            board[row][col] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false; // No move to undo in this column
}

bool FourInRowBoard::has_four_from(int start_row, int start_col, int delta_row, int delta_col, char symbol) const {
    for(int k = 0 ; k < WIN_COUNT ; ++k) {
        int r = start_row + k * delta_row;
        int c = start_col + k * delta_col;
        if (!in_bounds(r, c) || board[r][c] != symbol) {
            return false;
        }
    }
    return true;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} }; 
    for(int r = 0; r < rows; ++r) {
        for(int c = 0; c < columns; ++c) {
            if (board[r][c] == sym) {
                for(const auto& dir : directions) {
                    if (has_four_from(r, c, dir[0], dir[1], sym)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}
std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this);
}
std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    valid_moves.reserve(columns); // Reserve space for efficiency
    for(int c = 0; c < columns; ++c) {
        int row = find_lowest_empty_row(c);
        if (row != -1) {
            valid_moves.emplace_back(row, c, symbol);
        }
    }
    return valid_moves;
}

FourInRowSmartAI::FourInRowSmartAI(std::string name, char symbol) : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}
char FourInRowSmartAI::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}
int FourInRowSmartAI::evaluate_window(const std::array<char,4>& window) const {
    char aisymbol = this->get_symbol();
    char opp_sym = opponent_symbol();
    int ai_count = static_cast<int>(std::count(window.begin(), window.end(), aisymbol));
    int opp_count = static_cast<int>(std::count(window.begin(), window.end(), opp_sym));
    int empty_count = static_cast<int>(std::count(window.begin(), window.end(), ' '));
    if (ai_count > 0 && opp_count > 0) return 0; // Mixed window
    if (ai_count == 3 && empty_count == 1) return 15; 
    if (ai_count == 2 && empty_count == 2) return 4;
    if (opp_count == 3 && empty_count == 1) return -20;
    if (opp_count == 2 && empty_count == 2) return -4;
    return 0;
}
int FourInRowSmartAI::score_position(const bgf::Board<char>& b)const {
    const auto& grid = b.get_board_matrix();
    int rows = b.get_rows();
    int cols = b.get_columns();
    int score = 0;
    int center_col = cols / 2;
    int center_ai = 0;
    for(int r = 0; r < rows; ++r) {
        if (grid[r][center_col] == this->get_symbol()) {
            center_ai++;
        }
    } score += center_ai * 6; // Center column preference
    
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char,4> window = { grid[r][c], grid[r][c+1], grid[r][c+2], grid[r][c+3] };
            score += evaluate_window(window);
        }
    }
    for (int c = 0; c < cols; ++c) {
        for (int r = 0; r <= rows - 4; ++r) {
            std::array<char,4> window = { grid[r][c], grid[r+1][c], grid[r+2][c], grid[r+3][c] };
            score += evaluate_window(window);
        }
    }
    for (int r = 0; r <= rows - 4; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char,4> window = { grid[r][c], grid[r+1][c+1], grid[r+2][c+2], grid[r+3][c+3] };
            score += evaluate_window(window);
        }
    }
    for(int r = 3; r < rows; ++r) {
        for (int c = 0; c <= cols - 4; ++c) {
            std::array<char,4> window = { grid[r][c], grid[r-1][c+1], grid[r-2][c+2], grid[r-3][c+3] };
            score += evaluate_window(window);
        }
    }
    return score;
}

bool FourInRowSmartAI::is_terminal(const bgf::Board<char>& b, int& terminal_score, int depth) const {
    bgf::Player<char> self_player(this->get_name(), this->get_symbol(), bgf::PlayerType::AI);
    bgf::Player<char> opponent("opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    
    
    if (b.is_win(self_player)) {
        terminal_score = 100000 - depth*100; // Prefer quicker wins
        return true;
    }
    
    if (b.is_win(opponent)) {
        terminal_score = -100000 + depth*100; // Prefer delaying losses
        return true;
    }
    if (b.is_draw(self_player)) {
        terminal_score = 0; // Draw
        return true;
    }
    return false;
}
int FourInRowSmartAI::alpha_beta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizingPlayer) const {
    int terminal_score = 0;
    if (is_terminal(sim_board, terminal_score, depth)) {
        return terminal_score ;
    }
    if (depth >= MAX_DEPTH) {
        return score_position(sim_board);
    }
    
    if (maximizingPlayer) {
        int maxEval = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->get_symbol())) {
            sim_board.update_board(move);
            maxEval = std::max(maxEval, alpha_beta(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, maxEval);
            if (beta <= alpha) break; // Beta cut-off
        }
        return maxEval;
    } else {
        int minEval = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            minEval = std::min(minEval, alpha_beta(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, minEval);
            if (beta <= alpha) break; // Alpha cut-off
        }
        return minEval;
    }
}
std::optional<bgf::Move<char>> FourInRowSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) {
        return std::nullopt;
    }
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if(!sim_board) {
        return std::nullopt;
    }
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->get_symbol());
    if (candidates.empty()) {
        return std::nullopt;
    }
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();
    for(const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alpha_beta(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourInRowConsoleUI::FourInRowConsoleUI() : bgf::ConsoleUI<char>() {}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)->std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<FourInRowSmartAI>(name, symbol);
            case bgf::PlayerType::HUMAN:
                default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create_player("Player 1", 'X'), create_player("Player 2", 'O') };
}
std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter your move (column 0 to 6): ";
    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column number between 0 and 6: ";
    }
    return bgf::Move<char>(0, col, player.get_symbol());
}
