#include "pyramid.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace std;



pyramid_Board::pyramid_Board() : bgf::Board<char>(3, 5, '.') {
    for (int x = 0; x < rows; x++) {
        for (int y = 0; y < columns; y++) {
            if (abs(y - 2) > x) {
                board[x][y] = ' ';
            }
        }
    }
}

bool pyramid_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!(in_bounds(x, y)) || board[x][y] != '.') return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool pyramid_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;
    board[x][y] = '.';
    --n_moves;
    return true;
}

bool pyramid_Board::is_win(const bgf::Player<char>& player) const {
    static const int lines[7][3][2] = {
        {{1, 1}, {1, 2}, {1, 3}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{2, 1}, {2, 2}, {2, 3}},
        {{2, 2}, {2, 3}, {2, 4}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}},
        {{0, 2}, {1, 3}, {2, 4}}
    };
    char s = player.get_symbol();
    for (const auto& line : lines) {
        if (board[line[0][0]][line[0][1]] == s &&
            board[line[1][0]][line[1][1]] == s &&
            board[line[2][0]][line[2][1]] == s) {
            return true;
        }
    }
    return false;
}

bool pyramid_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<bgf::Move<char>> pyramid_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int x = 0; x < rows; x++) {
        for (int y = 0; y < columns; y++) {
            if (board[x][y] == '.') {
                moves.emplace_back(x, y, symbol);
            }
        }
    }
    return moves;
}

unique_ptr<bgf::Board<char>> pyramid_Board::clone() const {
    return make_unique<pyramid_Board>(*this);
}



PyramidAI::PyramidAI(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

optional<bgf::Move<char>> PyramidAI::choose_move() {
    if (!boardPtr) return nullopt;
    auto copy = boardPtr->clone();

    optional<bgf::Move<char>> best;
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

int PyramidAI::evaluate(bgf::Board<char>& b, const bgf::Move<char>& move) {
    char me = move.get_symbol();
    char other = (me == 'X') ? 'O' : 'X';
    bgf::Player<char> mover("", me, bgf::PlayerType::AI);

    b.update_board(move);
    int score = 0;
    if (b.is_win(mover)) {
        score = 10 - b.get_n_moves();
    } else if (!b.is_draw(mover)) {
        int best_reply = -1000;
        for (const auto& reply : b.get_valid_moves(other)) {
            best_reply = max(best_reply, evaluate(b, reply));
        }
        score = -best_reply;
    }
    b.undo_move(move);
    return score;
}



shared_ptr<bgf::Player<char>> pyramid_UI::create_player(const string& label, char symbol) {
    string name = prompt_player_name(label);
    switch (prompt_player_type(label)) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<PyramidAI>(name, symbol);
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

array<shared_ptr<bgf::Player<char>>, 2> pyramid_UI::setup_players() {
    auto first = create_player("Player X", 'X');
    auto second = create_player("Player O", 'O');
    return {first, second};
}

optional<bgf::Move<char>> pyramid_UI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << ") enter row and column: ";
    if (!(cin >> x >> y)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
