#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <vector>
#include "Tic-tac-toe_game_4.h"

namespace {

constexpr int ID_CELL_BASE = 1000;
constexpr int ID_LETTER_EDIT = 2001;
constexpr int ID_P1_MODE = 2002;
constexpr int ID_P2_MODE = 2003;
constexpr int ID_NEW_GAME = 2004;
constexpr int ID_STATUS_LABEL = 2005;
constexpr UINT_PTR TIMER_BOT_TURN = 1;

HWND g_cells[3][3] = {};
HWND g_letterEdit = nullptr;
HWND g_p1Combo = nullptr;
HWND g_p2Combo = nullptr;
HWND g_statusLabel = nullptr;
HFONT g_cellFont = nullptr;

std::shared_ptr<wordBoard> g_board;
std::shared_ptr<bgf::Player<char>> g_players[2];
int g_turn = 0;
bool g_gameOver = false;
bool g_botBusy = false;

bgf::PlayerType mode_from_combo(HWND combo) {
    int sel = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    if (sel == 1) return bgf::PlayerType::RANDOM;
    if (sel == 2) return bgf::PlayerType::AI;
    return bgf::PlayerType::HUMAN;
}

std::shared_ptr<bgf::Player<char>> make_player(const std::string& name, char sym, bgf::PlayerType type) {
    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<wordRandomPlayer>(name, sym);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<wordMinimaxPlayer>(name, sym);
    }
    return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
}

void set_status(const std::wstring& msg) {
    if (g_statusLabel) {
        SetWindowTextW(g_statusLabel, msg.c_str());
    }
}

void refresh_board_ui() {
    if (!g_board) return;
    bool humanTurn = (!g_gameOver && !g_botBusy &&
                      g_players[g_turn] &&
                      g_players[g_turn]->get_type() == bgf::PlayerType::HUMAN);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char ch = g_board->get_cell(r, c);
            wchar_t text[2] = { (ch == ' ') ? L'\0' : static_cast<wchar_t>(ch), L'\0' };
            SetWindowTextW(g_cells[r][c], text);
            EnableWindow(g_cells[r][c], (humanTurn && ch == ' ') ? TRUE : FALSE);
        }
    }
}

void schedule_bot_if_needed(HWND hwnd) {
    if (g_gameOver || !g_players[g_turn]) return;
    if (g_players[g_turn]->get_type() != bgf::PlayerType::HUMAN) {
        g_botBusy = true;
        refresh_board_ui();
        set_status(L"Bot is thinking...");
        SetTimer(hwnd, TIMER_BOT_TURN, 180, nullptr);
    } else {
        g_botBusy = false;
        refresh_board_ui();
        std::wstring pName(g_players[g_turn]->get_name().begin(), g_players[g_turn]->get_name().end());
        set_status(L"Turn: " + pName + L" (type A-Z and click a cell)");
    }
}

void check_game_state(HWND hwnd) {
    if (!g_board || !g_players[0] || !g_players[1]) return;

    if (g_board->is_win(*g_players[g_turn])) {
        KillTimer(hwnd, TIMER_BOT_TURN);
        g_botBusy = false;
        g_gameOver = true;
        std::wstring wname(g_players[g_turn]->get_name().begin(), g_players[g_turn]->get_name().end());
        set_status(wname + L" wins! Click New Game.");
        refresh_board_ui();
        return;
    }

    if (g_board->is_draw(*g_players[g_turn])) {
        KillTimer(hwnd, TIMER_BOT_TURN);
        g_botBusy = false;
        g_gameOver = true;
        set_status(L"Draw! Click New Game.");
        refresh_board_ui();
        return;
    }

    g_turn = 1 - g_turn;
    schedule_bot_if_needed(hwnd);
}

void start_new_game(HWND hwnd) {
    KillTimer(hwnd, TIMER_BOT_TURN);
    g_botBusy = false;
    g_gameOver = false;
    g_turn = 0;

    g_board = std::make_shared<wordBoard>();
    bgf::PlayerType t1 = mode_from_combo(g_p1Combo);
    bgf::PlayerType t2 = mode_from_combo(g_p2Combo);

    g_players[0] = make_player("Player 1", '1', t1);
    g_players[1] = make_player("Player 2", '2', t2);
    g_players[0]->set_board_ptr(g_board.get());
    g_players[1]->set_board_ptr(g_board.get());

    refresh_board_ui();
    schedule_bot_if_needed(hwnd);
}

char get_chosen_letter() {
    wchar_t buf[8] = {};
    GetWindowTextW(g_letterEdit, buf, 8);
    wchar_t ch = buf[0];
    if (ch >= L'a' && ch <= L'z') ch = static_cast<wchar_t>(ch - L'a' + L'A');
    if (ch >= L'A' && ch <= L'Z') return static_cast<char>(ch);
    return 'A';
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_cellFont = CreateFontW(
            28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

        CreateWindowW(L"STATIC", L"Player 1:", WS_CHILD | WS_VISIBLE,
                      20, 16, 65, 22, hwnd, nullptr, nullptr, nullptr);
        g_p1Combo = CreateWindowW(L"COMBOBOX", nullptr,
                                  WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                  88, 14, 115, 120, hwnd,
                                  reinterpret_cast<HMENU>(ID_P1_MODE), nullptr, nullptr);

        CreateWindowW(L"STATIC", L"Player 2:", WS_CHILD | WS_VISIBLE,
                      215, 16, 65, 22, hwnd, nullptr, nullptr, nullptr);
        g_p2Combo = CreateWindowW(L"COMBOBOX", nullptr,
                                  WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                  283, 14, 115, 120, hwnd,
                                  reinterpret_cast<HMENU>(ID_P2_MODE), nullptr, nullptr);

        const wchar_t* modes[] = { L"Human", L"Random", L"Smart AI" };
        for (const wchar_t* m : modes) {
            SendMessageW(g_p1Combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(m));
            SendMessageW(g_p2Combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(m));
        }
        SendMessageW(g_p1Combo, CB_SETCURSEL, 0, 0);
        SendMessageW(g_p2Combo, CB_SETCURSEL, 1, 0);

        CreateWindowW(L"STATIC", L"Letter (A-Z):", WS_CHILD | WS_VISIBLE,
                      20, 52, 90, 22, hwnd, nullptr, nullptr, nullptr);
        g_letterEdit = CreateWindowW(L"EDIT", L"A",
                                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER,
                                     115, 50, 45, 24, hwnd,
                                     reinterpret_cast<HMENU>(ID_LETTER_EDIT), nullptr, nullptr);
        SendMessageW(g_letterEdit, EM_SETLIMITTEXT, 1, 0);

        CreateWindowW(L"BUTTON", L"New Game", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      270, 48, 128, 28, hwnd,
                      reinterpret_cast<HMENU>(ID_NEW_GAME), nullptr, nullptr);

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = ID_CELL_BASE + r * 3 + c;
                g_cells[r][c] = CreateWindowW(
                    L"BUTTON", L"",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    90 + c * 78, 95 + r * 78, 72, 72,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    nullptr, nullptr);
                if (g_cellFont) {
                    SendMessageW(g_cells[r][c], WM_SETFONT,
                                 reinterpret_cast<WPARAM>(g_cellFont), TRUE);
                }
            }
        }

        g_statusLabel = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                      20, 340, 385, 24, hwnd,
                                      reinterpret_cast<HMENU>(ID_STATUS_LABEL), nullptr, nullptr);

        start_new_game(hwnd);
        return 0;
    }

    case WM_TIMER: {
        if (wParam == TIMER_BOT_TURN) {
            KillTimer(hwnd, TIMER_BOT_TURN);
            if (g_gameOver || !g_board || !g_players[g_turn]) {
                g_botBusy = false;
                refresh_board_ui();
                return 0;
            }
            auto mv = g_players[g_turn]->choose_move();
            if (!mv.has_value() || !g_board->update_board(*mv)) {
                g_botBusy = false;
                g_gameOver = true;
                set_status(L"No valid move available.");
                refresh_board_ui();
                return 0;
            }
            check_game_state(hwnd);
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_NEW_GAME) {
            start_new_game(hwnd);
            return 0;
        }
        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 9) {
            if (g_gameOver || g_botBusy || !g_board || !g_players[g_turn]) return 0;
            if (g_players[g_turn]->get_type() != bgf::PlayerType::HUMAN) return 0;

            int idx = id - ID_CELL_BASE;
            int r = idx / 3;
            int c = idx % 3;
            char letter = get_chosen_letter();

            bgf::Move<char> mv(r, c, letter);
            if (!g_board->update_board(mv)) {
                set_status(L"Cell is already occupied!");
                return 0;
            }

            check_game_state(hwnd);
            return 0;
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_BOT_TURN);
        if (g_cellFont) {
            DeleteObject(g_cellFont);
            g_cellFont = nullptr;
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const wchar_t CLASS_NAME[] = L"WordTicTacToeWin32";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"Word Tic-Tac-Toe (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 430, 420,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}