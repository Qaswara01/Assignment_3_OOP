// Win32 main menu and GUI for all 11 games (replaces the console main).
#undef UNICODE
#undef _UNICODE
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <random>
#include <string>
#include <type_traits>

#include "BoardGame_Framework.h"
#include "SUS.h"
#include "FourInRow.h"
#include "game3_5x5.h"
#include "Tic-tac-toe_game_4.h"
#include "Misere_Tice_Tac_Toe.h"
#include "Diamond_Tice_Tac_Toe.h"
#include "4D_board_game.h"
#include "pyramid.h"
#include "Numerical_Game.h"
#include "obstacles.h"
#include "Memory_Tice-tac-toe.h"

namespace {

enum { G_SUS, G_FOUR, G_FIVE, G_WORD, G_MISERE, G_DIAMOND, G_MOVING,
       G_PYRAMID, G_NUMERIC, G_OBSTACLES, G_MEMORY, G_COUNT };

struct Info { const char* name; const char* hint; };
const Info GAMES[G_COUNT] = {
    {"SUS", "Player 1 places S, player 2 places U. Most S-U-S lines wins."},
    {"Four-in-a-Row", "Click a column. Connect four to win."},
    {"5x5 Tic-Tac-Toe", "After 24 moves, the most three-in-a-rows wins."},
    {"Word Tic-Tac-Toe", "Pick a letter, then click a cell. Complete a word to win."},
    {"Misere Tic-Tac-Toe", "Making three in a row loses."},
    {"Diamond Tic-Tac-Toe", "Make a line of 3 and a line of 4 in different directions."},
    {"4x4 Tic-Tac-Toe", "Click your piece, then an adjacent empty cell. Line up 3."},
    {"Pyramid Tic-Tac-Toe", "Line up three to win."},
    {"Numerical Tic-Tac-Toe", "Pick a number, then click a cell. A line of 15 wins."},
    {"Obstacles Tic-Tac-Toe", "Four in a row wins. Obstacles appear every two moves."},
    {"Memory Tic-Tac-Toe", "Marks are hidden. Remember who played where."}
};

using Grid = std::vector<std::vector<char>>;

int countThrees(const Grid& g, char s) {
    const int d[4][2] = {{0,1},{1,0},{1,1},{1,-1}};
    int n = 0, size = static_cast<int>(g.size());
    for (int r = 0; r < size; ++r)
        for (int c = 0; c < size; ++c)
            for (auto& v : d) {
                int er = r + 2 * v[0], ec = c + 2 * v[1];
                if (er < size && ec >= 0 && ec < size && g[r][c] == s &&
                    g[r + v[0]][c + v[1]] == s && g[er][ec] == s) ++n;
            }
    return n;
}

// The 5x5 minimax has no depth limit and would freeze, so use a greedy player.
struct FiveAI : bgf::Player<char> {
    FiveAI(std::string n, char s) : bgf::Player<char>(n, s, bgf::PlayerType::AI) {}
    std::optional<bgf::Move<char>> choose_move() override {
        Grid g = boardPtr->get_board_matrix();
        char opp = symbol == 'X' ? 'O' : 'X';
        std::optional<bgf::Move<char>> best;
        int bestScore = -1000;
        for (const auto& m : boardPtr->get_valid_moves(symbol)) {
            int r = m.get_x(), c = m.get_y();
            g[r][c] = symbol;
            int score = 10 * countThrees(g, symbol);
            g[r][c] = opp;
            score += 8 * countThrees(g, opp) + 4 - std::abs(r - 2) - std::abs(c - 2);
            g[r][c] = ' ';
            if (score > bestScore) { bestScore = score; best = m; }
        }
        return best;
    }
};

// Wins if it can, otherwise avoids giving the opponent an immediate word.
struct WordAI : bgf::Player<char> {
    std::mt19937 rng{std::random_device{}()};
    WordAI(std::string n, char s) : bgf::Player<char>(n, s, bgf::PlayerType::AI) {}

    std::vector<bgf::Move<char>> moves(const bgf::Board<char>& b) const {
        std::vector<bgf::Move<char>> all;
        for (const auto& m : b.get_valid_moves(symbol))
            for (char ch = 'A'; ch <= 'Z'; ++ch) all.emplace_back(m.get_x(), m.get_y(), ch);
        return all;
    }
    bool wins(bgf::Board<char>& b, const bgf::Move<char>& m) const {
        b.update_board(m);
        bool won = b.is_win(*this);
        b.undo_move(m);
        return won;
    }
    std::optional<bgf::Move<char>> choose_move() override {
        auto b = boardPtr->clone();
        auto all = moves(*b);
        if (all.empty()) return std::nullopt;
        for (const auto& m : all) if (wins(*b, m)) return m;
        std::shuffle(all.begin(), all.end(), rng);
        for (const auto& m : all) {
            b->update_board(m);
            bool safe = true;
            for (const auto& reply : moves(*b))
                if (wins(*b, reply)) { safe = false; break; }
            b->undo_move(m);
            if (safe) return m;
        }
        return all.front();
    }
};

// Type-erased game, so char and int boards share one screen.
struct IGame {
    virtual ~IGame() = default;
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual std::string cell(int r, int c) const = 0;   // "#" means blocked
    virtual bool selected(int r, int c) const = 0;
    virtual bool click(int r, int c, int choice) = 0;  // false = illegal move
    virtual bool stepAI() = 0;
    virtual bool over() const = 0;
    virtual bool humanTurn() const = 0;
    virtual std::string status() const = 0;
    virtual std::vector<int> choices() const = 0;      // letters or numbers
};

template <class T>
class Game : public IGame {
    int id, selRow = -1, selCol = -1;
    std::shared_ptr<bgf::Board<T>> board;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players;
    bgf::GameEngine<T> engine;
public:
    Game(int id, std::shared_ptr<bgf::Board<T>> b,
         std::array<std::shared_ptr<bgf::Player<T>>, 2> p)
        : id(id), board(b), players(p), engine(b, p) {}

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }
    bool selected(int r, int c) const override { return r == selRow && c == selCol; }
    bool over() const override { return engine.get_status() != bgf::GameStatus::IN_PROGRESS; }
    bool humanTurn() const override {
        return !over() && engine.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    bool stepAI() override { return engine.step_ai(); }

    std::string cell(int r, int c) const override {
        if constexpr (std::is_same_v<T, int>) {
            int v = board->get_cell(r, c);
            return v ? std::to_string(v) : "";
        } else {
            char v = id == G_DIAMOND ? board->get_display_matrix()[r][c] : board->get_cell(r, c);
            if (id == G_PYRAMID && v == ' ') return "#";
            if (v == ' ' || v == '.') return "";
            if (id == G_MEMORY && !over()) return "?";
            return std::string(1, v);
        }
    }

    std::vector<int> choices() const override {
        std::vector<int> v;
        if (id == G_WORD)
            for (int ch = 'A'; ch <= 'Z'; ++ch) v.push_back(ch);
        if (id == G_NUMERIC && !over()) {
            for (const auto& m : board->get_valid_moves(engine.get_current_player().get_symbol()))
                v.push_back(static_cast<int>(m.get_symbol()));
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end()), v.end());
        }
        return v;
    }

    bool click(int r, int c, int choice) override {
        T sym = engine.get_current_player().get_symbol();
        if (id == G_MOVING) {
            if (board->get_cell(r, c) == sym) { selRow = r; selCol = c; return true; }
            if (selRow < 0 || !engine.submit_move(bgf::Move<T>(r, c, sym, selRow, selCol)))
                return false;
            selRow = selCol = -1;
            return true;
        }
        T value = (id == G_WORD || id == G_NUMERIC) ? static_cast<T>(choice) : sym;
        return engine.submit_move(bgf::Move<T>(r, c, value));
    }

    std::string status() const override {
        std::string s = over() ? engine.get_status_message()
                               : engine.get_current_player().get_name() + "'s turn";
        if constexpr (std::is_same_v<T, int>) {
            if (!over())
                s += engine.get_current_player().get_symbol() == 1 ? " (odd)" : " (even)";
        } else {
            if (!over() && id != G_WORD)
                s += std::string(" (") + engine.get_current_player().get_symbol() + ")";
            if (id == G_SUS) {
                auto* b = static_cast<const SUSBoard*>(board.get());
                s += "   S: " + std::to_string(b->get_score_symbol('S')) +
                     "   U: " + std::to_string(b->get_score_symbol('U'));
            }
            if (id == G_FIVE) {
                int x = countThrees(board->get_board_matrix(), 'X');
                int o = countThrees(board->get_board_matrix(), 'O');
                // XOBoard only ever reports a draw, so decide the winner here.
                if (over()) s = x == o ? "Draw!" : players[x > o ? 0 : 1]->get_name() + " wins!";
                s += "   X: " + std::to_string(x) + "   O: " + std::to_string(o);
            }
        }
        return s;
    }
};

template <class B, class AI, class T = char>
std::unique_ptr<IGame> build(int id, const std::string (&names)[2], const int (&types)[2],
                             T first, T second) {
    using Random = std::conditional_t<std::is_same_v<B, wordBoard>,
                                      wordRandomPlayer, bgf::RandomPlayer<T>>;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> p;
    for (int i = 0; i < 2; ++i) {
        T s = i ? second : first;
        if (types[i] == 1) p[i] = std::make_shared<Random>(names[i], s);
        else if (types[i] == 2) p[i] = std::make_shared<AI>(names[i], s);
        else p[i] = std::make_shared<bgf::Player<T>>(names[i], s, bgf::PlayerType::HUMAN);
    }
    return std::make_unique<Game<T>>(id, std::make_shared<B>(), p);
}

std::unique_ptr<IGame> createGame(int id, const std::string (&n)[2], const int (&t)[2]) {
    switch (id) {
    case G_SUS:       return build<SUSBoard, SUSSmartAI>(id, n, t, 'S', 'U');
    case G_FOUR:      return build<FourInRowBoard, FourInRowSmartAI>(id, n, t, 'X', 'O');
    case G_FIVE:      return build<XOBoard, FiveAI>(id, n, t, 'X', 'O');
    case G_WORD:      return build<wordBoard, WordAI>(id, n, t, 'X', 'O');
    case G_MISERE:    return build<Inverse_XOBoard, Inverse_XOMinimaxPlayer>(id, n, t, 'X', 'O');
    case G_DIAMOND:   return build<DiamondBoard, DiamondMinimaxPlayer>(id, n, t, 'X', 'O');
    case G_MOVING:    return build<fourD_Board, AIPlayer>(id, n, t, 'X', 'O');
    case G_PYRAMID:   return build<pyramid_Board, PyramidAI>(id, n, t, 'X', 'O');
    case G_NUMERIC:   return build<Num_Board, Num_MinimaxPlayer, int>(id, n, t, 1, 2);
    case G_OBSTACLES: return build<obs_Board, New_AI>(id, n, t, 'X', 'O');
    default:          return build<Tice_tac_toeBoard, Tice_tac_toeMinimaxPlayer>(id, n, t, 'X', 'O');
    }
}

// ---------------- Window ----------------
constexpr int WIDTH = 640, HEIGHT = 680, TOP = 190;
constexpr int ID_MENU = 100, ID_START = 200, ID_BACK = 201;

HWND menuBtn[G_COUNT], label[2], nameBox[2], typeBox[2], startBtn, backBtn, choiceBox;
HFONT uiFont, titleFont;
std::unique_ptr<IGame> game;
int current = -1;

HFONT makeFont(int height, int weight) {
    return CreateFontA(-height, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       CLEARTYPE_QUALITY, 0, "Segoe UI");
}

HWND add(HWND parent, const char* cls, const char* text, DWORD style,
         int x, int y, int w, int h, int id = 0) {
    HWND c = CreateWindowExA(0, cls, text, WS_CHILD | style, x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageA(c, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont), TRUE);
    return c;
}

int choiceValue() {
    LRESULT i = SendMessageA(choiceBox, CB_GETCURSEL, 0, 0);
    return i < 0 ? 0 : static_cast<int>(SendMessageA(choiceBox, CB_GETITEMDATA, i, 0));
}

void refresh(HWND hwnd) {
    int previous = choiceValue();
    SendMessageA(choiceBox, CB_RESETCONTENT, 0, 0);
    std::vector<int> values = game ? game->choices() : std::vector<int>{};
    int pick = 0;
    for (int v : values) {
        std::string text = v >= 'A' ? std::string(1, static_cast<char>(v)) : std::to_string(v);
        int i = static_cast<int>(SendMessageA(choiceBox, CB_ADDSTRING, 0,
                                              reinterpret_cast<LPARAM>(text.c_str())));
        SendMessageA(choiceBox, CB_SETITEMDATA, i, v);
        if (v == previous) pick = i;
    }
    SendMessageA(choiceBox, CB_SETCURSEL, pick, 0);
    ShowWindow(choiceBox, values.empty() || game->over() ? SW_HIDE : SW_SHOW);
    InvalidateRect(hwnd, nullptr, TRUE);
    if (game && !game->over() && !game->humanTurn()) SetTimer(hwnd, 1, 500, nullptr);
}

void showScreen(HWND hwnd, int id) {
    KillTimer(hwnd, 1);
    game.reset();
    current = id;
    for (HWND b : menuBtn) ShowWindow(b, id < 0 ? SW_SHOW : SW_HIDE);
    int cmd = id < 0 ? SW_HIDE : SW_SHOW;
    for (HWND c : {label[0], label[1], nameBox[0], nameBox[1], typeBox[0], typeBox[1],
                   startBtn, backBtn})
        ShowWindow(c, cmd);
    refresh(hwnd);
}

void start(HWND hwnd) {
    KillTimer(hwnd, 1);
    std::string names[2];
    int types[2];
    for (int i = 0; i < 2; ++i) {
        char buf[64] = {};
        GetWindowTextA(nameBox[i], buf, sizeof(buf));
        names[i] = buf[0] ? buf : "Player " + std::to_string(i + 1);
        types[i] = static_cast<int>(SendMessageA(typeBox[i], CB_GETCURSEL, 0, 0));
    }
    game = createGame(current, names, types);
    refresh(hwnd);
}

// Board position and cell size for the current game.
void layout(int& left, int& size) {
    size = std::min({600 / game->cols(), 470 / game->rows(), 120});
    left = (WIDTH - size * game->cols()) / 2;
}

void text(HDC dc, const std::string& s, RECT r, HFONT font, COLORREF color) {
    SelectObject(dc, font);
    SetTextColor(dc, color);
    DrawTextA(dc, s.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void fill(HDC dc, const RECT& r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void paint(HDC dc) {
    const COLORREF ink = RGB(25, 35, 50);
    SetBkMode(dc, TRANSPARENT);
    if (current < 0) {
        text(dc, "FCAI Board Games", {0, 30, WIDTH, 80}, titleFont, ink);
        return;
    }
    text(dc, GAMES[current].name, {110, 8, WIDTH - 110, 44}, titleFont, ink);
    text(dc, GAMES[current].hint, {0, 46, WIDTH, 68}, uiFont, ink);
    text(dc, game ? game->status() : "Set up the players, then press Start.",
         {10, 150, 490, 180}, uiFont, ink);
    if (!game) return;

    int left, size;
    layout(left, size);
    HFONT markFont = makeFont(size * 6 / 10, FW_BOLD);
    for (int r = 0; r < game->rows(); ++r)
        for (int c = 0; c < game->cols(); ++c) {
            std::string v = game->cell(r, c);
            if (v == "#" && current != G_OBSTACLES) continue;
            RECT box{left + c * size, TOP + r * size, left + (c + 1) * size, TOP + (r + 1) * size};
            COLORREF bg = current == G_FOUR ? RGB(30, 85, 170) : RGB(255, 255, 255);
            if (game->selected(r, c)) bg = RGB(255, 220, 100);
            if (v == "#") bg = RGB(75, 80, 90);
            fill(dc, box, bg);
            FrameRect(dc, &box, static_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
            COLORREF mark = v == "X" || v == "S" ? RGB(210, 50, 45) : RGB(30, 90, 190);
            if (current == G_FOUR) {
                HBRUSH disc = CreateSolidBrush(v == "X" ? RGB(235, 64, 52)
                              : v == "O" ? RGB(250, 204, 21) : RGB(240, 242, 245));
                HGDIOBJ old = SelectObject(dc, disc);
                Ellipse(dc, box.left + 6, box.top + 6, box.right - 6, box.bottom - 6);
                SelectObject(dc, old);
                DeleteObject(disc);
            } else if (v != "#") {
                text(dc, v, box, markFont, mark);
            }
        }
    SelectObject(dc, uiFont);
    DeleteObject(markFont);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        for (int i = 0; i < G_COUNT; ++i)
            menuBtn[i] = add(hwnd, "BUTTON", GAMES[i].name, WS_TABSTOP,
                             60 + (i % 2) * 270, 120 + (i / 2) * 70, 250, 52, ID_MENU + i);
        backBtn = add(hwnd, "BUTTON", "Menu", WS_TABSTOP, 16, 12, 80, 30, ID_BACK);
        for (int i = 0; i < 2; ++i) {
            int y = 76 + i * 34;
            label[i] = add(hwnd, "STATIC", i ? "Player 2" : "Player 1", 0, 40, y + 4, 70, 22);
            nameBox[i] = add(hwnd, "EDIT", i ? "Player 2" : "Player 1",
                             WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 115, y, 200, 26);
            SendMessageA(nameBox[i], EM_SETLIMITTEXT, 63, 0);
            typeBox[i] = add(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP,
                             330, y, 150, 120);
            for (const char* t : {"Human", "Random", "Smart AI"})
                SendMessageA(typeBox[i], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t));
            SendMessageA(typeBox[i], CB_SETCURSEL, i ? 2 : 0, 0);
        }
        startBtn = add(hwnd, "BUTTON", "Start", WS_TABSTOP, 500, 76, 110, 60, ID_START);
        choiceBox = add(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                        500, 152, 110, 250);
        showScreen(hwnd, -1);
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (HIWORD(wp) != BN_CLICKED) break;
        if (id >= ID_MENU && id < ID_MENU + G_COUNT) showScreen(hwnd, id - ID_MENU);
        else if (id == ID_START) start(hwnd);
        else if (id == ID_BACK) showScreen(hwnd, -1);
        return 0;
    }

    case WM_LBUTTONDOWN: {
        if (!game || !game->humanTurn()) return 0;
        int left, size;
        layout(left, size);
        int x = static_cast<short>(LOWORD(lp)) - left, y = static_cast<short>(HIWORD(lp)) - TOP;
        if (x < 0 || y < 0 || x / size >= game->cols() || y / size >= game->rows()) return 0;
        if (game->click(y / size, x / size, choiceValue())) refresh(hwnd);
        else MessageBeep(MB_ICONWARNING);
        return 0;
    }

    case WM_TIMER:
        KillTimer(hwnd, 1);
        if (game && !game->over() && !game->humanTurn()) {
            SetCursor(LoadCursor(nullptr, IDC_WAIT));
            if (game->stepAI()) refresh(hwnd);
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        paint(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

} // namespace

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    uiFont = makeFont(16, FW_NORMAL);
    titleFont = makeFont(28, FW_BOLD);

    WNDCLASSA wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = "FcaiGames";
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r{0, 0, WIDTH, HEIGHT};
    AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "FCAI Board Games", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                                nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 0;
    ShowWindow(hwnd, show);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        if (IsDialogMessageA(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    DeleteObject(uiFont);
    DeleteObject(titleFont);
    return 0;
}