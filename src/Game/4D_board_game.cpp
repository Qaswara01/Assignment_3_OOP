#include "4D_Board_game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>


fourD_Board::fourD_Board() : bgf::Board<char>(4, 4, '.') {
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
}

bool fourD_Board::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    auto [from_X, from_Y] = *move.get_origin();
    int to_X = move.get_x();
    int to_Y = move.get_y();
    if (!in_bounds(to_X, to_Y) || !in_bounds(from_X, from_Y)) return false;
    if (board[from_X][from_Y] != move.get_symbol()) return false;
    if (board[to_X][to_Y] != '.') return false;
    if ((std::abs(to_X - from_X) + std::abs(to_Y - from_Y)) != 1) return false;

    board[to_X][to_Y] = move.get_symbol();
    board[from_X][from_Y] = '.';
    ++n_moves;
    return true;
}

bool fourD_Board::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    auto [fromX, fromY] = *move.get_origin();
    board[fromX][fromY] = move.get_symbol();
    board[move.get_x()][move.get_y()] = '.';
    n_moves--;
    return true;
}

bool fourD_Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int r = 0; r <= 3; r++) {
        for (int c = 0; c <= 3; c++) {
            if (board[r][c] != s) continue;
            for (const auto& d : dirs) {
                int dr = d[0], dc = d[1];

                if (!in_bounds(r + (2 * dr), c + (2 * dc))) continue;
                if (board[r + dr][c + dc] == s
                    && board[r + (2 * dr)][c + (2 * dc)] == s) return true;
            }
        }
    }
    return false;
}

bool fourD_Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves >= 100) return true;
    char opponent = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(opponent).empty();
}

std::vector<bgf::Move<char>> fourD_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dirs[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
    for (int r = 0; r <= 3; r++) {
        for (int c = 0; c <= 3; c++) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : dirs) {
                int toR = r + d[0], toC = c + d[1];
                if (in_bounds(toR, toC) && board[toR][toC] == '.')
                    moves.emplace_back(toR, toC, symbol, r, c);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> fourD_Board::clone() const {
    return std::make_unique<fourD_Board>(*this);
}


AIPlayer::AIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

char AIPlayer::other(char s) {
    return s == 'X' ? 'O' : 'X';
}

int AIPlayer::evaluate(const bgf::Board<char>& b, char me) {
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

int AIPlayer::score_move(bgf::Board<char>& b, const bgf::Move<char>& move,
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

std::optional<bgf::Move<char>> AIPlayer::choose_move() {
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

    std::uniform_int_distribution<std::size_t> pick(0, choices.size() - 1);
    return choices[pick(rng)];
}


std::shared_ptr<bgf::Player<char>> fourD_UI::create_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    switch (prompt_player_type(label)) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<AIPlayer>(name, symbol);
    default:
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> fourD_UI::setup_players() {
    auto first = create_player("Player X", 'X');
    auto second = create_player("Player O", 'O');
    return {first, second};
}

std::optional<bgf::Move<char>> fourD_UI::get_human_move(const bgf::Player<char>& player) {
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter from_row from_column to_row to_column: ";
    int fr, fc, tr, tc;
    bool ok = static_cast<bool>(std::cin >> fr >> fc >> tr >> tc);
    if (std::cin.eof() && !ok) std::exit(0);
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (!ok) return std::nullopt;
    return bgf::Move<char>(tr, tc, player.get_symbol(), fr, fc);
}
