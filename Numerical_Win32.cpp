#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>
#include <vector>
#include "Numerical_Game.h"

namespace {

constexpr int IDC_CELL_BASE = 100; // 100..108 for 3x3 grid
constexpr int IDC_BTN_RESET = 200;
constexpr int IDC_CMB_P1    = 201; // Player 1 (odd: 1,3,5,7,9)
constexpr int IDC_CMB_P2    = 202; // Player 2 (even: 2,4,6,8)
constexpr int IDC_CMB_NUM   = 203; // Selected number for human move

enum class SlotType {
    Human = 0,
    Random = 1,
    SmartAI = 2
};

struct GameState {
    Num_Board board;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
    int current_turn = 0; // 0 -> symbol 1 (odd), 1 -> symbol 2 (even)
    bool game_over = false;
    SlotType p1_type = SlotType::Human;
    SlotType p2_type = SlotType::SmartAI;

    HWND hwnd_status = nullptr;
    HWND hwnd_p1 = nullptr;
    HWND hwnd_p2 = nullptr;
    HWND hwnd_num = nullptr;
    std::array<HWND, 9> cell_buttons{};
};

std::shared_ptr<bgf::Player<int>> make_player_for_slot(SlotType type, const std::string& name, int symbol) {
    switch (type) {
    case SlotType::Random:
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    case SlotType::SmartAI:
        return std::make_shared<Num_MinimaxPlayer>(name, symbol);
    case SlotType::Human:
    default:
        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}

void refresh_allowed_numbers(GameState& state) {
    if (!state.hwnd_num) return;
    SendMessageW(state.hwnd_num, CB_RESETCONTENT, 0, 0);

    const auto& cur = *state.players[state.current_turn];
    int sym = cur.get_symbol(); // 1 -> odd, 2 -> even
    auto valid = state.board.get_valid_moves(sym);

    std::vector<int> nums;
    for (const auto& m : valid) {
        int val = m.get_symbol();
        bool exists = false;
        for (int x : nums) {
            if (x == val) {
                exists = true;
                break;
            }
        }
        if (!exists) nums.push_back(val);
    }

    for (int val : nums) {
        std::wstring s = std::to_wstring(val);
        SendMessageW(state.hwnd_num, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
    }
    if (!nums.empty()) {
        SendMessageW(state.hwnd_num, CB_SETCURSEL, 0, 0);
    }
    EnableWindow(state.hwnd_num, (!state.game_over && cur.get_type() == bgf::PlayerType::HUMAN && !nums.empty()) ? TRUE : FALSE);
}

void update_ui(GameState& state) {
    auto disp = state.board.get_display_matrix();
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            int idx = r * 3 + c;
            int val = disp[r][c];
            std::wstring label = (val == 0) ? L"" : std::to_wstring(val);
            SetWindowTextW(state.cell_buttons[idx], label.c_str());
            EnableWindow(state.cell_buttons[idx], (!state.game_over && val == 0) ? TRUE : FALSE);
        }
    }
    refresh_allowed_numbers(state);
}

void set_status(GameState& state, const std::wstring& msg) {
    if (state.hwnd_status) {
        SetWindowTextW(state.hwnd_status, msg.c_str());
    }
}

void init_players(GameState& state) {
    state.players[0] = make_player_for_slot(state.p1_type, "Player 1 (Odd)", 1);
    state.players[1] = make_player_for_slot(state.p2_type, "Player 2 (Even)", 2);
}

void check_end_or_advance(GameState& state) {
    const auto& cur_player = *state.players[state.current_turn];

    if (state.board.is_win(cur_player)) {
        state.game_over = true;
        update_ui(state);
        std::wstring wname(cur_player.get_name().begin(), cur_player.get_name().end());
        set_status(state, L"Winner: " + wname + L"! Click Reset to play again.");
        return;
    }

    if (state.board.is_draw(cur_player)) {
        state.game_over = true;
        update_ui(state);
        set_status(state, L"Game ended in a Draw! Click Reset to play again.");
        return;
    }

    state.current_turn = 1 - state.current_turn;
    const auto& next_player = *state.players[state.current_turn];
    std::wstring nname(next_player.get_name().begin(), next_player.get_name().end());
    std::wstring allowed = (next_player.get_symbol() == 1) ? L"1,3,5,7,9" : L"2,4,6,8";
    set_status(state, L"Turn: " + nname + L" (Allowed: " + allowed + L")");
}

void run_automated_turns(GameState& state) {
    while (!state.game_over) {
        auto& cur = state.players[state.current_turn];
        if (cur->get_type() == bgf::PlayerType::HUMAN) {
            break;
        }

        std::optional<bgf::Move<int>> ai_move;
        if (auto* smart = dynamic_cast<Num_MinimaxPlayer*>(cur.get())) {
            ai_move = smart->choose_move();
        } else if (auto* rnd = dynamic_cast<bgf::RandomPlayer<int>*>(cur.get())) {
            ai_move = rnd->choose_move();
        }

        if (!ai_move.has_value()) {
            auto valid = state.board.get_valid_moves(cur->get_symbol());
            if (!valid.empty()) {
                ai_move = valid.front();
            }
        }

        if (!ai_move.has_value()) {
            break;
        }

        if (!state.board.update_board(*ai_move)) {
            break;
        }

        check_end_or_advance(state);
    }
    update_ui(state);
}

void reset_game(GameState& state) {
    state.board = Num_Board();
    state.current_turn = 0;
    state.game_over = false;
    init_players(state);
    update_ui(state);

    const auto& first = *state.players[0];
    std::wstring fname(first.get_name().begin(), first.get_name().end());
    set_status(state, L"Turn: " + fname + L" (Allowed: 1,3,5,7,9)");

    run_automated_turns(state);
}

void populate_player_combo(HWND cmb, SlotType selected) {
    SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Human"));
    SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Random"));
    SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Smart AI"));
    SendMessageW(cmb, CB_SETCURSEL, static_cast<int>(selected), 0);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<GameState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* created = new GameState();
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(created));

        CreateWindowW(L"STATIC", L"P1:", WS_CHILD | WS_VISIBLE,
                      15, 18, 28, 24, hwnd, nullptr, nullptr, nullptr);
        created->hwnd_p1 = CreateWindowW(
            L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            44, 15, 100, 120, hwnd, reinterpret_cast<HMENU>(IDC_CMB_P1), nullptr, nullptr);
        populate_player_combo(created->hwnd_p1, created->p1_type);

        CreateWindowW(L"STATIC", L"P2:", WS_CHILD | WS_VISIBLE,
                      150, 18, 28, 24, hwnd, nullptr, nullptr, nullptr);
        created->hwnd_p2 = CreateWindowW(
            L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            179, 15, 100, 120, hwnd, reinterpret_cast<HMENU>(IDC_CMB_P2), nullptr, nullptr);
        populate_player_combo(created->hwnd_p2, created->p2_type);

        CreateWindowW(L"BUTTON", L"Reset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      290, 15, 86, 26, hwnd, reinterpret_cast<HMENU>(IDC_BTN_RESET), nullptr, nullptr);

        CreateWindowW(L"STATIC", L"Number:", WS_CHILD | WS_VISIBLE,
                      15, 52, 65, 22, hwnd, nullptr, nullptr, nullptr);
        created->hwnd_num = CreateWindowW(
            L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            82, 49, 80, 140, hwnd, reinterpret_cast<HMENU>(IDC_CMB_NUM), nullptr, nullptr);

        int start_x = 65;
        int start_y = 85;
        int size = 80;
        int gap = 8;

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int idx = r * 3 + c;
                int x = start_x + c * (size + gap);
                int y = start_y + r * (size + gap);
                created->cell_buttons[idx] = CreateWindowW(
                    L"BUTTON", L"",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    x, y, size, size,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CELL_BASE + idx)),
                    nullptr, nullptr);
            }
        }

        created->hwnd_status = CreateWindowW(
            L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            20, 345, 365, 42, hwnd, nullptr, nullptr, nullptr);

        reset_game(*created);
        return 0;
    }

    case WM_COMMAND: {
        if (!state) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_BTN_RESET && code == BN_CLICKED) {
            reset_game(*state);
            return 0;
        }

        if ((id == IDC_CMB_P1 || id == IDC_CMB_P2) && code == CBN_SELCHANGE) {
            int s1 = static_cast<int>(SendMessageW(state->hwnd_p1, CB_GETCURSEL, 0, 0));
            int s2 = static_cast<int>(SendMessageW(state->hwnd_p2, CB_GETCURSEL, 0, 0));
            if (s1 >= 0 && s1 <= 2 && s2 >= 0 && s2 <= 2) {
                state->p1_type = static_cast<SlotType>(s1);
                state->p2_type = static_cast<SlotType>(s2);
                reset_game(*state);
            }
            return 0;
        }

        if (id >= IDC_CELL_BASE && id < IDC_CELL_BASE + 9 && code == BN_CLICKED) {
            if (state->game_over) return 0;
            const auto& cur = *state->players[state->current_turn];
            if (cur.get_type() != bgf::PlayerType::HUMAN) return 0;

            int sel_idx = static_cast<int>(SendMessageW(state->hwnd_num, CB_GETCURSEL, 0, 0));
            if (sel_idx < 0) return 0;

            wchar_t buf[16]{};
            SendMessageW(state->hwnd_num, CB_GETLBTEXT, sel_idx, reinterpret_cast<LPARAM>(buf));
            int chosen_num = _wtoi(buf);

            int idx = id - IDC_CELL_BASE;
            int r = idx / 3;
            int c = idx % 3;

            bgf::Move<int> mv(r, c, chosen_num);
            if (state->board.update_board(mv)) {
                check_end_or_advance(*state);
                update_ui(*state);
                run_automated_turns(*state);
            }
            return 0;
        }
        break;
    }

    case WM_DESTROY: {
        delete state;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"NumericalWin32Class";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Numerical Tic-Tac-Toe (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 410, 435,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}