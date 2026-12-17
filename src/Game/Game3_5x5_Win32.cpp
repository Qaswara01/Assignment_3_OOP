#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include "BoardGame_Framework.h"
#include "game3_5x5.h"
#include <array>
#include <memory>
#include <string>

namespace {

constexpr int GRID_ROWS = 5;
constexpr int GRID_COLS = 5;
constexpr int CELL_SIZE = 84;
constexpr int BOARD_LEFT = 45;
constexpr int BOARD_TOP = 90;

constexpr UINT_PTR TIMER_AI_TURN = 1;

constexpr int IDC_EDIT_P1_NAME  = 301;
constexpr int IDC_COMBO_P1_TYPE = 302;
constexpr int IDC_EDIT_P2_NAME  = 303;
constexpr int IDC_COMBO_P2_TYPE = 304;
constexpr int IDC_BTN_START     = 305;
constexpr int IDC_BTN_SETTINGS  = 306;

struct AppState {
    bool in_setup_screen = true;

    HWND hLblP1Name = nullptr;
    HWND hEditP1Name = nullptr;
    HWND hLblP1Type = nullptr;
    HWND hComboP1Type = nullptr;

    HWND hLblP2Name = nullptr;
    HWND hEditP2Name = nullptr;
    HWND hLblP2Type = nullptr;
    HWND hComboP2Type = nullptr;

    HWND hBtnStart = nullptr;
    HWND hBtnSettings = nullptr;

    std::shared_ptr<XOBoard> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::shared_ptr<bgf::GameEngine<char>> engine;

    std::string p1_name = "Player X";
    std::string p2_name = "Player O";
    int p1_mode = 0; // 0 = Human, 1 = Random, 2 = Smart AI
    int p2_mode = 1; // 0 = Human, 1 = Random, 2 = Smart AI
};

std::string wide_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()),
                                   nullptr, 0, nullptr, nullptr);
    std::string out(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()),
                        out.data(), size, nullptr, nullptr);
    return out;
}

std::wstring utf8_to_wide(const std::string& str) {
    if (str.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()),
                                   nullptr, 0);
    std::wstring out(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()),
                        out.data(), size);
    return out;
}

std::string trim_copy(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return {};
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

void set_controls_visibility(AppState& state, bool setup_mode) {
    int setupCmd = setup_mode ? SW_SHOW : SW_HIDE;
    int playCmd  = setup_mode ? SW_HIDE : SW_SHOW;

    ShowWindow(state.hLblP1Name, setupCmd);
    ShowWindow(state.hEditP1Name, setupCmd);
    ShowWindow(state.hLblP1Type, setupCmd);
    ShowWindow(state.hComboP1Type, setupCmd);

    ShowWindow(state.hLblP2Name, setupCmd);
    ShowWindow(state.hEditP2Name, setupCmd);
    ShowWindow(state.hLblP2Type, setupCmd);
    ShowWindow(state.hComboP2Type, setupCmd);

    ShowWindow(state.hBtnStart, setupCmd);
    ShowWindow(state.hBtnSettings, playCmd);
}

void read_setup_inputs(AppState& state) {
    wchar_t buf1[128]{};
    wchar_t buf2[128]{};

    if (state.hEditP1Name) GetWindowTextW(state.hEditP1Name, buf1, 128);
    if (state.hEditP2Name) GetWindowTextW(state.hEditP2Name, buf2, 128);

    state.p1_mode = state.hComboP1Type
        ? static_cast<int>(SendMessageW(state.hComboP1Type, CB_GETCURSEL, 0, 0))
        : 0;
    state.p2_mode = state.hComboP2Type
        ? static_cast<int>(SendMessageW(state.hComboP2Type, CB_GETCURSEL, 0, 0))
        : 1;

    std::string n1 = trim_copy(wide_to_utf8(buf1));
    std::string n2 = trim_copy(wide_to_utf8(buf2));

    auto default_name = [](int mode, const char* fallback_human) -> std::string {
        if (mode == 2) return "Smart AI";
        if (mode == 1) return "Random PC";
        return fallback_human;
    };

    state.p1_name = n1.empty() ? default_name(state.p1_mode, "Player X") : n1;
    state.p2_name = n2.empty() ? default_name(state.p2_mode, "Player O") : n2;
}

std::shared_ptr<bgf::Player<char>> make_player(const std::string& name, char symbol, int mode) {
    if (mode == 2) {
        return std::make_shared<XOMinimaxPlayer>(name, symbol);
    } else if (mode == 1) {
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

void trigger_ai_if_needed(HWND hwnd, AppState& state) {
    if (state.in_setup_screen || !state.engine ||
        state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return;
    }
    const auto& current = state.engine->get_current_player();
    if (current.get_type() != bgf::PlayerType::HUMAN) {
        SetTimer(hwnd, TIMER_AI_TURN, 180, nullptr);
    }
}

void launch_match(HWND hwnd, AppState& state) {
    read_setup_inputs(state);
    state.board = std::make_shared<XOBoard>();

    auto playerX = make_player(state.p1_name, 'X', state.p1_mode);
    auto playerO = make_player(state.p2_name, 'O', state.p2_mode);

    state.players = { playerX, playerO };
    state.engine = std::make_shared<bgf::GameEngine<char>>(
        state.board, state.players, nullptr);

    state.in_setup_screen = false;
    set_controls_visibility(state, false);
    SetFocus(hwnd);
    InvalidateRect(hwnd, nullptr, TRUE);
    trigger_ai_if_needed(hwnd, state);
}

void draw_setup_screen(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    HBRUSH bgBrush = CreateSolidBrush(RGB(24, 28, 36));
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(235, 240, 245));

    std::wstring title = L"5x5 Tic-Tac-Toe (XO) — Game Setup";
    TextOutW(hdc, 40, 24, title.c_str(), static_cast<int>(title.size()));

    std::wstring hint = L"Choose name and type for BOTH players, then click Start Game.";
    TextOutW(hdc, 40, 52, hint.c_str(), static_cast<int>(hint.size()));
}

void draw_play_screen(HWND hwnd, HDC hdc, const AppState& state) {
    RECT rc;
    GetClientRect(hwnd, &rc);

    HBRUSH bgBrush = CreateSolidBrush(RGB(24, 28, 36));
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(235, 240, 245));

    std::wstring statusText = L"Click a cell (0-4) | R: Restart";
    if (state.engine) {
        if (state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            std::string msg = state.engine->get_status_message();
            statusText = utf8_to_wide(msg) + L"  (R: Restart)";
        } else {
            const auto& cur = state.engine->get_current_player();
            std::string turnInfo = "Turn: " + cur.get_name() + " (" + cur.get_symbol() + ")";
            statusText = utf8_to_wide(turnInfo) + L" | R: Restart";
        }
    }
    TextOutW(hdc, BOARD_LEFT, 20, statusText.c_str(), static_cast<int>(statusText.size()));

    for (int i = 0; i < GRID_COLS; ++i) {
        std::wstring label = std::to_wstring(i);
        TextOutW(hdc, BOARD_LEFT + i * CELL_SIZE + CELL_SIZE / 2 - 4, BOARD_TOP - 22,
                 label.c_str(), static_cast<int>(label.size()));
        TextOutW(hdc, BOARD_LEFT - 18, BOARD_TOP + i * CELL_SIZE + CELL_SIZE / 2 - 8,
                 label.c_str(), static_cast<int>(label.size()));
    }

    if (state.board && state.players[0] && state.players[1]) {
        int s1 = state.board->count(*state.players[0]);
        int s2 = state.board->count(*state.players[1]);
        std::string scoreStr =
            state.players[0]->get_name() + " (X): " + std::to_string(s1) +
            "   |   " +
            state.players[1]->get_name() + " (O): " + std::to_string(s2);
        std::wstring wScore = utf8_to_wide(scoreStr);
        TextOutW(hdc, BOARD_LEFT, BOARD_TOP + GRID_ROWS * CELL_SIZE + 14,
                 wScore.c_str(), static_cast<int>(wScore.size()));
    }

    if (!state.board) return;
    const auto& grid = state.board->get_board_matrix();

    HBRUSH cellBrush = CreateSolidBrush(RGB(38, 45, 58));
    HPEN borderPen = CreatePen(PS_SOLID, 2, RGB(70, 82, 102));
    HPEN xPen = CreatePen(PS_SOLID, 5, RGB(235, 64, 52));
    HPEN oPen = CreatePen(PS_SOLID, 5, RGB(250, 204, 21));

    HGDIOBJ oldBrush = SelectObject(hdc, cellBrush);
    HGDIOBJ oldPen = SelectObject(hdc, borderPen);

    for (int r = 0; r < GRID_ROWS; ++r) {
        for (int c = 0; c < GRID_COLS; ++c) {
            int left = BOARD_LEFT + c * CELL_SIZE;
            int top = BOARD_TOP + r * CELL_SIZE;
            int right = left + CELL_SIZE;
            int bottom = top + CELL_SIZE;

            SelectObject(hdc, cellBrush);
            SelectObject(hdc, borderPen);
            Rectangle(hdc, left, top, right, bottom);

            char ch = grid[r][c];
            int pad = 18;
            if (ch == 'X') {
                SelectObject(hdc, xPen);
                MoveToEx(hdc, left + pad, top + pad, nullptr);
                LineTo(hdc, right - pad, bottom - pad);
                MoveToEx(hdc, right - pad, top + pad, nullptr);
                LineTo(hdc, left + pad, bottom - pad);
            } else if (ch == 'O') {
                SelectObject(hdc, oPen);
                SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Ellipse(hdc, left + pad, top + pad, right - pad, bottom - pad);
            }
        }
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(cellBrush);
    DeleteObject(borderPen);
    DeleteObject(xPen);
    DeleteObject(oPen);
}

void fill_player_type_combo(HWND hCombo, int defaultIndex) {
    SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Human"));
    SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Random"));
    SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Smart AI"));
    SendMessageW(hCombo, CB_SETCURSEL, defaultIndex, 0);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<AppState*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
        auto* appState = reinterpret_cast<AppState*>(createStruct->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(appState));

        HINSTANCE hInst = createStruct->hInstance;

        appState->hLblP1Name = CreateWindowExW(
            0, L"STATIC", L"Player X Name:",
            WS_CHILD | WS_VISIBLE,
            40, 100, 145, 22, hwnd, nullptr, hInst, nullptr);

        appState->hEditP1Name = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            195, 98, 250, 26,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_P1_NAME)), hInst, nullptr);

        appState->hLblP1Type = CreateWindowExW(
            0, L"STATIC", L"Player X Type:",
            WS_CHILD | WS_VISIBLE,
            40, 140, 145, 22, hwnd, nullptr, hInst, nullptr);

        appState->hComboP1Type = CreateWindowExW(
            0, L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            195, 138, 250, 140,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_P1_TYPE)), hInst, nullptr);
        fill_player_type_combo(appState->hComboP1Type, 0);

        appState->hLblP2Name = CreateWindowExW(
            0, L"STATIC", L"Player O Name:",
            WS_CHILD | WS_VISIBLE,
            40, 195, 145, 22, hwnd, nullptr, hInst, nullptr);

        appState->hEditP2Name = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            195, 193, 250, 26,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_P2_NAME)), hInst, nullptr);

        appState->hLblP2Type = CreateWindowExW(
            0, L"STATIC", L"Player O Type:",
            WS_CHILD | WS_VISIBLE,
            40, 235, 145, 22, hwnd, nullptr, hInst, nullptr);

        appState->hComboP2Type = CreateWindowExW(
            0, L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            195, 233, 250, 140,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_P2_TYPE)), hInst, nullptr);
        fill_player_type_combo(appState->hComboP2Type, 1);

        appState->hBtnStart = CreateWindowExW(
            0, L"BUTTON", L"Start Game",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            195, 290, 250, 36,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_START)), hInst, nullptr);

        appState->hBtnSettings = CreateWindowExW(
            0, L"BUTTON", L"Setup / Names",
            WS_CHILD | BS_PUSHBUTTON,
            BOARD_LEFT + GRID_COLS * CELL_SIZE - 135, 14, 135, 28,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_SETTINGS)), hInst, nullptr);

        set_controls_visibility(*appState, true);
        return 0;
    }

    case WM_COMMAND: {
        if (!state) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_BTN_START && code == BN_CLICKED) {
            KillTimer(hwnd, TIMER_AI_TURN);
            launch_match(hwnd, *state);
            return 0;
        }

        if (id == IDC_BTN_SETTINGS && code == BN_CLICKED) {
            KillTimer(hwnd, TIMER_AI_TURN);
            state->in_setup_screen = true;
            set_controls_visibility(*state, true);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        if (!state || state->in_setup_screen || !state->engine ||
            state->engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            return 0;
        }
        const auto& cur = state->engine->get_current_player();
        if (cur.get_type() != bgf::PlayerType::HUMAN) {
            return 0;
        }

        int mx = LOWORD(lParam);
        int my = HIWORD(lParam);

        if (mx >= BOARD_LEFT && mx < BOARD_LEFT + GRID_COLS * CELL_SIZE &&
            my >= BOARD_TOP && my < BOARD_TOP + GRID_ROWS * CELL_SIZE) {
            int col = (mx - BOARD_LEFT) / CELL_SIZE;
            int row = (my - BOARD_TOP) / CELL_SIZE;
            bgf::Move<char> move(row, col, cur.get_symbol());
            if (state->engine->submit_move(move)) {
                InvalidateRect(hwnd, nullptr, FALSE);
                trigger_ai_if_needed(hwnd, *state);
            }
        }
        return 0;
    }

    case WM_TIMER: {
        if (wParam == TIMER_AI_TURN && state && !state->in_setup_screen && state->engine) {
            KillTimer(hwnd, TIMER_AI_TURN);
            if (state->engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                state->engine->step_ai();
                InvalidateRect(hwnd, nullptr, FALSE);
                trigger_ai_if_needed(hwnd, *state);
            }
        }
        return 0;
    }

    case WM_KEYDOWN: {
        if (state && !state->in_setup_screen && (wParam == 'R' || wParam == 'r')) {
            KillTimer(hwnd, TIMER_AI_TURN);
            launch_match(hwnd, *state);
        }
        return 0;
    }

    case WM_PAINT: {
        if (state) {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (state->in_setup_screen) {
                draw_setup_screen(hwnd, hdc);
            } else {
                draw_play_screen(hwnd, hdc, *state);
            }
            EndPaint(hwnd, &ps);
        }
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_AI_TURN);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"XO5x5Win32Window";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    AppState state;
    int winWidth = BOARD_LEFT * 2 + GRID_COLS * CELL_SIZE + 16;
    int winHeight = BOARD_TOP + GRID_ROWS * CELL_SIZE + 90;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"5x5 XO - CS213 Win32 GUI",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        winWidth, winHeight,
        nullptr, nullptr, hInstance, &state
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}