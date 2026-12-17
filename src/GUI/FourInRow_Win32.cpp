#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include "BoardGame_Framework.h"
#include "FourInRow.h"
#include <array>
#include <memory>
#include <string>

namespace {

constexpr int GRID_ROWS = 6;
constexpr int GRID_COLS = 7;
constexpr int CELL_SIZE = 74;
constexpr int BOARD_LEFT = 30;
constexpr int BOARD_TOP = 88;

constexpr UINT_PTR TIMER_AI_TURN = 1;

constexpr int IDC_EDIT_MY_NAME  = 201;
constexpr int IDC_EDIT_OPP_NAME = 202;
constexpr int IDC_COMBO_OPP     = 203;
constexpr int IDC_COMBO_SYMBOL  = 204;
constexpr int IDC_BTN_START     = 205;
constexpr int IDC_BTN_SETTINGS  = 206;

struct AppState {
    bool in_setup_screen = true;

    HWND hLblMyName = nullptr;
    HWND hEditMyName = nullptr;
    HWND hLblOppName = nullptr;
    HWND hEditOppName = nullptr;
    HWND hLblOppType = nullptr;
    HWND hComboOpp = nullptr;
    HWND hLblSymbol = nullptr;
    HWND hComboSymbol = nullptr;
    HWND hBtnStart = nullptr;
    HWND hBtnSettings = nullptr;

    std::shared_ptr<FourInRowBoard> fiar_board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::shared_ptr<bgf::GameEngine<char>> engine;

    std::string my_name = "Player 1";
    std::string opp_name = "Smart AI";
    bool opponent_is_ai = true;
    char human_symbol = 'X';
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

    ShowWindow(state.hLblMyName, setupCmd);
    ShowWindow(state.hEditMyName, setupCmd);
    ShowWindow(state.hLblOppName, setupCmd);
    ShowWindow(state.hEditOppName, setupCmd);
    ShowWindow(state.hLblOppType, setupCmd);
    ShowWindow(state.hComboOpp, setupCmd);
    ShowWindow(state.hLblSymbol, setupCmd);
    ShowWindow(state.hComboSymbol, setupCmd);
    ShowWindow(state.hBtnStart, setupCmd);

    ShowWindow(state.hBtnSettings, playCmd);
}

void read_setup_inputs(AppState& state) {
    wchar_t bufMy[128]{};
    wchar_t bufOpp[128]{};

    if (state.hEditMyName) GetWindowTextW(state.hEditMyName, bufMy, 128);
    if (state.hEditOppName) GetWindowTextW(state.hEditOppName, bufOpp, 128);

    int oppSel = state.hComboOpp
        ? static_cast<int>(SendMessageW(state.hComboOpp, CB_GETCURSEL, 0, 0))
        : 0;
    state.opponent_is_ai = (oppSel != 1); // 0 = Smart AI, 1 = Random

    int symSel = state.hComboSymbol
        ? static_cast<int>(SendMessageW(state.hComboSymbol, CB_GETCURSEL, 0, 0))
        : 0;
    state.human_symbol = (symSel == 1) ? 'O' : 'X'; // 0 = X, 1 = O

    std::string m = trim_copy(wide_to_utf8(bufMy));
    std::string o = trim_copy(wide_to_utf8(bufOpp));

    state.my_name = m.empty() ? "Player 1" : m;
    if (!o.empty()) {
        state.opp_name = o;
    } else {
        state.opp_name = state.opponent_is_ai ? "Smart AI" : "Random PC";
    }
}

void trigger_ai_if_needed(HWND hwnd, AppState& state) {
    if (state.in_setup_screen || !state.engine ||
        state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return;
    }
    const auto& current = state.engine->get_current_player();
    if (current.get_type() != bgf::PlayerType::HUMAN) {
        SetTimer(hwnd, TIMER_AI_TURN, 140, nullptr);
    }
}

void launch_match(HWND hwnd, AppState& state) {
    read_setup_inputs(state);
    state.fiar_board = std::make_shared<FourInRowBoard>();

    char opp_sym = (state.human_symbol == 'X') ? 'O' : 'X';

    auto human_player = std::make_shared<bgf::Player<char>>(
        state.my_name, state.human_symbol, bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> opp_player;
    if (state.opponent_is_ai) {
        opp_player = std::make_shared<FourInRowSmartAI>(state.opp_name, opp_sym);
    } else {
        opp_player = std::make_shared<bgf::RandomPlayer<char>>(state.opp_name, opp_sym);
    }

    if (state.human_symbol == 'X') {
        state.players = { human_player, opp_player };
    } else {
        state.players = { opp_player, human_player };
    }

    state.engine = std::make_shared<bgf::GameEngine<char>>(
        state.fiar_board, state.players, nullptr);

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

    std::wstring title = L"Four-in-a-Row — Game Setup";
    TextOutW(hdc, 40, 24, title.c_str(), static_cast<int>(title.size()));

    std::wstring hint = L"Please enter ur display name and choose opponent (AI or Random).";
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

    std::wstring statusText = L"Click a column (0-6) | R: Restart";
    if (state.engine) {
        if (state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            std::string msg = state.engine->get_status_message();
            statusText = utf8_to_wide(msg) + L"  (R: Restart)";
        } else {
            const auto& cur = state.engine->get_current_player();
            std::string turnInfo = "Turn: " + cur.get_name() + " (" + cur.get_symbol() + ")";
            statusText = utf8_to_wide(turnInfo) + L" | Click column (0-6) | R: Restart";
        }
    }
    TextOutW(hdc, BOARD_LEFT, 20, statusText.c_str(), static_cast<int>(statusText.size()));

    for (int c = 0; c < GRID_COLS; ++c) {
        std::wstring colLabel = std::to_wstring(c);
        int xCenter = BOARD_LEFT + c * CELL_SIZE + CELL_SIZE / 2 - 4;
        TextOutW(hdc, xCenter, BOARD_TOP - 22, colLabel.c_str(), static_cast<int>(colLabel.size()));
    }

    RECT boardRect{
        BOARD_LEFT,
        BOARD_TOP,
        BOARD_LEFT + GRID_COLS * CELL_SIZE,
        BOARD_TOP + GRID_ROWS * CELL_SIZE
    };
    HBRUSH boardBrush = CreateSolidBrush(RGB(25, 82, 168));
    FillRect(hdc, &boardRect, boardBrush);
    DeleteObject(boardBrush);

    if (!state.fiar_board) return;
    const auto& grid = state.fiar_board->get_board_matrix();

    HBRUSH emptyBrush = CreateSolidBrush(RGB(24, 28, 36));
    HBRUSH xBrush = CreateSolidBrush(RGB(235, 64, 52));
    HBRUSH oBrush = CreateSolidBrush(RGB(250, 204, 21));
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(15, 45, 95));

    HGDIOBJ oldBrush = SelectObject(hdc, emptyBrush);
    HGDIOBJ oldPen = SelectObject(hdc, pen);

    int pad = 9;
    for (int r = 0; r < GRID_ROWS; ++r) {
        for (int c = 0; c < GRID_COLS; ++c) {
            char cell = grid[r][c];
            if (cell == 'X') {
                SelectObject(hdc, xBrush);
            } else if (cell == 'O') {
                SelectObject(hdc, oBrush);
            } else {
                SelectObject(hdc, emptyBrush);
            }

            int left = BOARD_LEFT + c * CELL_SIZE + pad;
            int top = BOARD_TOP + r * CELL_SIZE + pad;
            int right = BOARD_LEFT + (c + 1) * CELL_SIZE - pad;
            int bottom = BOARD_TOP + (r + 1) * CELL_SIZE - pad;

            Ellipse(hdc, left, top, right, bottom);
        }
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(emptyBrush);
    DeleteObject(xBrush);
    DeleteObject(oBrush);
    DeleteObject(pen);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<AppState*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
        auto* appState = reinterpret_cast<AppState*>(createStruct->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(appState));

        HINSTANCE hInst = createStruct->hInstance;

        appState->hLblMyName = CreateWindowExW(
            0, L"STATIC", L"Display Name:",
            WS_CHILD | WS_VISIBLE,
            40, 100, 140, 22, hwnd, nullptr, hInst, nullptr);

        appState->hEditMyName = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            195, 98, 260, 26,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_MY_NAME)), hInst, nullptr);

        appState->hLblOppName = CreateWindowExW(
            0, L"STATIC", L"Opponent Name:",
            WS_CHILD | WS_VISIBLE,
            40, 145, 145, 22, hwnd, nullptr, hInst, nullptr);

        appState->hEditOppName = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            195, 143, 260, 26,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_EDIT_OPP_NAME)), hInst, nullptr);

        appState->hLblOppType = CreateWindowExW(
            0, L"STATIC", L"Play Against:",
            WS_CHILD | WS_VISIBLE,
            40, 190, 140, 22, hwnd, nullptr, hInst, nullptr);

        appState->hComboOpp = CreateWindowExW(
            0, L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            195, 188, 260, 120,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_OPP)), hInst, nullptr);
        SendMessageW(appState->hComboOpp, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Smart AI"));
        SendMessageW(appState->hComboOpp, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Random"));
        SendMessageW(appState->hComboOpp, CB_SETCURSEL, 0, 0);

        appState->hLblSymbol = CreateWindowExW(
            0, L"STATIC", L"Your Symbol:",
            WS_CHILD | WS_VISIBLE,
            40, 235, 140, 22, hwnd, nullptr, hInst, nullptr);

        appState->hComboSymbol = CreateWindowExW(
            0, L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            195, 233, 260, 120,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COMBO_SYMBOL)), hInst, nullptr);
        SendMessageW(appState->hComboSymbol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"X (First)"));
        SendMessageW(appState->hComboSymbol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"O (Second)"));
        SendMessageW(appState->hComboSymbol, CB_SETCURSEL, 0, 0);

        appState->hBtnStart = CreateWindowExW(
            0, L"BUTTON", L"Start Game",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            195, 285, 260, 36,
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
            bgf::Move<char> move(0, col, cur.get_symbol());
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
    const wchar_t CLASS_NAME[] = L"FourInARowWin32Window";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassW(&wc);

    AppState state;
    int winWidth = BOARD_LEFT * 2 + GRID_COLS * CELL_SIZE + 16;
    int winHeight = BOARD_TOP + GRID_ROWS * CELL_SIZE + 65;

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Four-in-a-Row - CS213 Win32 GUI",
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
