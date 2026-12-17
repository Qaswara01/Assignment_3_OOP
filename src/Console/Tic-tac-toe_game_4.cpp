#pragma once
#include "Tic-tac-toe_game_4.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <string>
#include <algorithm>
#include <fstream>
#include<vector>
#include<unordered_set>
#include<cctype>
#include<cstdlib>
#include<ctime>
using namespace std;


// ====================wordBoard ====================

wordBoard::wordBoard() : bgf::Board<char>(3, 3, BLANK) {
}

bool wordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}


bool wordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool wordBoard::is_win(const bgf::Player<char>& player)const {
    //char s = player.get_symbol();
    string word;
    ifstream file("dic.txt");

    if (!file.is_open()) {
        cout << "can not open the dictionary";
        return false;
    };

    string x;
    static vector<string>dictionary;
    while ((file >> word) && (!dictionary.empty())) {
        dictionary.push_back(word);
    };


    for (int i = 0; i < 3; ++i) {
        // if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            // (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
        word = "";
        word += board[i][0];
        word += board[i][1];
        word += board[i][2];

        if (find(dictionary.begin(), dictionary.end(), word) != dictionary.end())

            return true;
        else
        {
            word = "";
            word += board[0][i];
            word += board[1][i];
            word += board[2][i];
            if (find(dictionary.begin(), dictionary.end(), word) != dictionary.end())
                return true;
        }
    }
    word = "";
    word += board[0][0];
    word += board[1][1];
    word += board[2][2];
    if (find(dictionary.begin(), dictionary.end(), word) != dictionary.end())

        return 1;
    else
    {
        word = "";
        word += board[0][2];
        word += board[1][1];
        word += board[2][0];
        if (find(dictionary.begin(), dictionary.end(), word) != dictionary.end())

            return 1;
        else return 0;
        //(board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
       // (board[0][2] == s && board[1][1] == s && board[2][0] == s);
    }
}

bool wordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>>wordBoard::clone() const {
    return std::make_unique<wordBoard>(*this);
}

std::vector<bgf::Move<char>>wordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== wordMinimaxPlayer ====================

wordMinimaxPlayer::wordMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char wordMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int wordMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> wordMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    char letter = 'A' + rand() % 26;
    std::vector<bgf::Move<char>>candidates;
    for (int i = 0;i < 3;i++) {
        for (int j = 0;j < 3;j++) {
            candidates.emplace_back(i, j, letter);
        }
    }
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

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

// ==================== wordConsoleUI ====================

wordConsoleUI::wordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> wordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<wordMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> wordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y and a letter (0 to 2): ";
    char letter;

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || (!isalpha(static_cast<unsigned char>(letter)))) {


        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2 and a letter:";
    }
    letter = toupper(letter);
    return bgf::Move<char>(x, y, letter);
}
