#include "BoardGame_Framework.h"
#include <iostream>
#include <algorithm>
#include <vector>
#include <random>
#include <climits>
#include <cstdlib>
using namespace std;

class New_Board : public bgf::Board<char>{
    private:
    mt19937 rng {random_device{}()};
    vector<pair<int, int>> empty_cells() const{
        vector<pair<int, int>> cells;
        for(int i = 0; i < rows; i++){
            for(int j = 0; j < columns; j++){
                if(board[i][j] == '.')
                cells.emplace_back(i,j);
            }
        }
        return cells;
    }

    void add_obstacles(int count){
        auto cells = empty_cells();
        shuffle(cells.begin(), cells.end(), rng);
        int n = min(count, static_cast<int>(cells.size()));
        for(int i = 0;i < n; i++){
                board[cells[i].first][cells[i].second] = '#';     
        }
    }

    bool has_four_symbols(char symbol) const{
        const int dirs[4][2] ={{0,1}, {1,0}, {1,1}, {1,-1}};
        for(int i = 0; i < rows; i++){
            for(int j = 0; j< columns; j++){
                for(auto& d : dirs){
                    int count = 0;
                    while (count <4)
                    {
                      int x = i + count * d[0];
                      int y = j + count * d[1];
                      if(!in_bounds(x, y) || board[x][y] != symbol) break;
                      ++count;
                    }
                    if(count == 4) return true;     
                }
            }
        }
        return false;
    }


    public:
    New_Board() : bgf::Board<char>(6, 6, '.'){}

    bool update_board(const bgf::Move<char>& move) override{
        int x = move.get_x();
        int y = move.get_y();
        char symbol = move.get_symbol();

        if(!in_bounds(x,y) || board[x][y] != '.') return false;
        board[x][y] = symbol;
        ++n_moves;
        if(n_moves % 2 == 0 && !has_four_symbols(symbol))
        add_obstacles(2);
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override{
        return has_four_symbols(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override{
        return !is_win(player) && empty_cells().empty();
    }

    vector<bgf::Move<char>> get_valid_moves(char symbol)const override{
        vector<bgf::Move<char>> moves;
        for(const auto& [x, y] :empty_cells())
        moves.emplace_back(x,y,symbol);
        return moves;
    }

};



class New_AI : public bgf::Player<char> {
private:
    using Grid = vector<vector<char>>;

    static constexpr int  N = 6;
    static constexpr int  L = 4;
    static constexpr int  WIN_SCORE = 100000;
    static constexpr char BLANK = '.';
    static constexpr char OBSTACLE = '#';

    char opponent;
    int  depth;


    static bool wins_at(const Grid& g, int x, int y) {
        static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };
        char s = g[x][y];
        for (auto& d : dirs) {
            int count = 1;
            for (int sign : { 1, -1 }) {
                int i = x + sign * d[0], j = y + sign * d[1];
                while (i >= 0 && i < N && j >= 0 && j < N && g[i][j] == s) {
                    ++count;
                    i += sign * d[0];
                    j += sign * d[1];
                }
            }
            if (count >= L) return true;
        }
        return false;
    }

   
    static int evaluate(const Grid& g, char me, char opp) {
        static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };
        static const int weight[L + 1] = { 0, 1, 10, 100, WIN_SCORE };
        int score = 0;
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                for (auto& d : dirs) {
                    int ei = i + d[0] * (L - 1), ej = j + d[1] * (L - 1);
                    if (ei < 0 || ei >= N || ej < 0 || ej >= N) continue;
                    int mine = 0, theirs = 0;
                    bool dead = false;
                    for (int k = 0; k < L; ++k) {
                        char c = g[i + d[0] * k][j + d[1] * k];
                        if (c == me) ++mine;
                        else if (c == opp) ++theirs;
                        else if (c == OBSTACLE) { dead = true; break; }
                    }
                    if (dead || (mine && theirs)) continue;
                    if (mine) score += weight[mine];
                    else if (theirs) score -= weight[theirs];
                }
        return score;
    }

    
    static vector<pair<int, int>> ordered_moves(const Grid& g) {
        vector<pair<int, int>> m;
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                if (g[i][j] == BLANK) m.emplace_back(i, j);
        auto dist = [](const pair<int, int>& p) {
            return abs(2 * p.first - (N - 1)) + abs(2 * p.second - (N - 1));
            };
        stable_sort(m.begin(), m.end(),
            [&](const auto& a, const auto& b) { return dist(a) < dist(b); });
        return m;
    }

  
    int negamax(Grid& g, int d, int alpha, int beta, char cur, char other) const {
        if (d == 0) return evaluate(g, cur, other);

        auto moves = ordered_moves(g);
        if (moves.empty()) return 0;   

        int best = INT_MIN;
        for (auto& [x, y] : moves) {
            g[x][y] = cur;
            int val = wins_at(g, x, y)
                ? WIN_SCORE + d                                 
                : -negamax(g, d - 1, -beta, -alpha, other, cur);
            g[x][y] = BLANK;

            best = max(best, val);
            alpha = max(alpha, val);
            if (alpha >= beta) break;
        }
        return best;
    }

public:
    New_AI(string name, char symbol, char opponent_symbol = '\0', int search_depth = 4)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
        opponent(opponent_symbol ? opponent_symbol : (symbol == 'X' ? 'O' : 'X')),
        depth(search_depth) {}

    optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* b = get_board_ptr();
        if (!b) return nullopt;

        Grid g = b->get_board_matrix();
        auto moves = ordered_moves(g);
        if (moves.empty()) return nullopt;

       
        for (auto& [x, y] : moves) {
            g[x][y] = symbol;
            bool win = wins_at(g, x, y);
            g[x][y] = BLANK;
            if (win) return bgf::Move<char>(x, y, symbol);
        }
       
        for (auto& [x, y] : moves) {
            g[x][y] = opponent;
            bool win = wins_at(g, x, y);
            g[x][y] = BLANK;
            if (win) return bgf::Move<char>(x, y, symbol);
        }
      
        int bestVal = INT_MIN, alpha = -INT_MAX, beta = INT_MAX;
        pair<int, int> bestMove = moves.front();
        for (auto& [x, y] : moves) {
            g[x][y] = symbol;
            int val = -negamax(g, depth - 1, -beta, -alpha, opponent, symbol);
            g[x][y] = BLANK;
            if (val > bestVal) { bestVal = val; bestMove = { x, y }; }
            alpha = max(alpha, val);
        }
        return bgf::Move<char>(bestMove.first, bestMove.second, symbol);
    }
};
