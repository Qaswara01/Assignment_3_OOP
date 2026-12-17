#define NOMINMAX
#include <windows.h>   
#include <memory>
#include <string>
#include "BoardGame_Framework.h"
#include "pyramid.h"


class PyramidMinimaxPlayer : public bgf::Player<char> {
public:
    PyramidMinimaxPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

    std::optional<bgf::Move<char>> choose_move() override {
        const auto* current = static_cast<const New_Board*>(get_board_ptr());
        if (!current) return std::nullopt;

        std::optional<bgf::Move<char>> best;
        int bestScore = -100;

        for (const auto& move : current->get_valid_moves(symbol)) {
            int score = Evaluate(*current, move);
            if (score > bestScore) {
                bestScore = score;
                best = move;
            }
        }
        return best;
    }

private:
    
    static int Evaluate(New_Board board, const bgf::Move<char>& move) {
        board.update_board(move);

        bgf::Player<char> mover("", move.get_symbol(), bgf::PlayerType::AI);
        if (board.is_win(mover)) return 10 - board.get_n_moves();
        if (board.is_draw(mover)) return 0;

        char other = (move.get_symbol() == 'X') ? 'O' : 'X';
        int bestReply = -100;
        for (const auto& reply : board.get_valid_moves(other)) {
            int score = Evaluate(board, reply);
            if (score > bestReply) bestReply = score;
        }
        return -bestReply;
    }
};

// Layout constants
const int ROWS = 3, COLS = 5;
const int CELL = 100, STEP = 105;
const int LEFT = 20, TOP = 160;
const int CLIENT_W = LEFT * 2 + COLS * STEP - 5;
const int CLIENT_H = TOP + ROWS * STEP - 5 + 20;
const int ID_NEW = 1;
const UINT_PTR AI_TIMER = 1;

// UI Handles
HWND g_cells[ROWS][COLS] = {}; 
HWND g_nameBox[2], g_typeBox[2]; 
HWND g_statusText;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

bool IsComputerTurn() {
    return g_game->get_status() == bgf::GameStatus::IN_PROGRESS &&
        g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN;
}


void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (!g_cells[r][c]) continue;
            char mark = board[r][c];
            char label[2] = { mark == '.' ? ' ' : mark, '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        const auto& player = g_game->get_current_player();
        std::string turn = "Turn: " + player.get_name() + " (" + player.get_symbol() + ")";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}


void Refresh(HWND hwnd) {
    UpdateScreen(hwnd);
    if (IsComputerTurn()) SetTimer(hwnd, AI_TIMER, 600, nullptr);
}


std::shared_ptr<bgf::Player<char>> MakePlayer(int i) {
    char symbol = (i == 0) ? 'X' : 'O';
    char text[64] = {};
    GetWindowTextA(g_nameBox[i], text, sizeof(text));
    std::string name = text[0] ? text : std::string("Player ") + symbol;

    LRESULT type = SendMessageA(g_typeBox[i], CB_GETCURSEL, 0, 0);
    if (type == 1) return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == 2) return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

void StartGame(HWND hwnd) {
    KillTimer(hwnd, AI_TIMER);
    auto board = std::make_shared<New_Board>();
    auto p1 = MakePlayer(0);
    auto p2 = MakePlayer(1);
    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    Refresh(hwnd);
}


void CreatePlayerRow(HWND hwnd, int i, int y) {
    CreateWindowA("STATIC", i == 0 ? "Player X:" : "Player O:", WS_VISIBLE | WS_CHILD,
        LEFT, y + 4, 70, 20, hwnd, nullptr, nullptr, nullptr);
    g_nameBox[i] = CreateWindowA("EDIT", i == 0 ? "Player X" : "Player O",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
        95, y, 250, 25, hwnd, nullptr, nullptr, nullptr);
    g_typeBox[i] = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
        355, y, 185, 120, hwnd, nullptr, nullptr, nullptr);
    for (const char* item : { "Human", "Random Computer", "Smart AI" })
        SendMessageA(g_typeBox[i], CB_ADDSTRING, 0, (LPARAM)item);
    SendMessageA(g_typeBox[i], CB_SETCURSEL, i == 0 ? 0 : 2, 0);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        CreatePlayerRow(hwnd, 0, 15);
        CreatePlayerRow(hwnd, 1, 50);
        CreateWindowA("BUTTON", "New Game", WS_VISIBLE | WS_CHILD,
            (CLIENT_W - 160) / 2, 87, 160, 35, hwnd, (HMENU)(INT_PTR)ID_NEW, nullptr, nullptr);
        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            LEFT, 132, CLIENT_W - LEFT * 2, 22, hwnd, nullptr, nullptr, nullptr);

        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

       
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (abs(c - 2) > r) continue;
                int id = 100 + (r * COLS + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    LEFT + c * STEP, TOP + r * STEP, CELL, CELL,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == ID_NEW) StartGame(hwnd);

        if (id >= 100 && id < 100 + ROWS * COLS && !IsComputerTurn()) {
            int row = (id - 100) / COLS;
            int col = (id - 100) % COLS;
            char sym = g_game->get_current_player().get_symbol();
            if (g_game->submit_move(bgf::Move<char>(row, col, sym)))
                Refresh(hwnd);
        }
        return 0;
    }

    if (msg == WM_TIMER) {
        KillTimer(hwnd, AI_TIMER);
        if (g_game->step_ai()) Refresh(hwnd);
        return 0;
    }

    if (msg == WM_DESTROY) {
        DeleteObject(g_bigFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "PyramidWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
    RECT rect = { 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&rect, style, FALSE);

    HWND hwnd = CreateWindowA("PyramidWindow", "Pyramid X-O Game", style,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
