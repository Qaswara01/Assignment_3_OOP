#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "BoardGame_Framework.h"
#include "SUS.h"
#include <array>
#include <memory>
#include <string>

namespace {

constexpr int ID_CELL_BASE   = 100; // 100 .. 108 for 3x3 cells
constexpr int ID_BTN_SYMBOL  = 200; // Toggle 'S' / 'U'
constexpr int ID_BTN_NEWGAME = 201; // Restart game
constexpr int ID_LBL_STATUS  = 202; // Status & scores label
constexpr int ID_EDT_P1_NAME = 203; // Player 1 name input
constexpr int ID_EDT_P2_NAME = 204; // Player 2 name input
constexpr int ID_BTN_P2_TYPE = 205; // Toggle AI / Random for Player 2

enum class OpponentMode {
    SMART_AI,
    RANDOM_AI
};

struct SUSGuiState {
    HWND hwnd = nullptr;
    HWND cellButtons[3][3]{};
    HWND symbolBtn = nullptr;
    HWND newGameBtn = nullptr;
    HWND statusLabel = nullptr;
    HWND p1NameEdit = nullptr;
    HWND p2NameEdit = nullptr;
    HWND p2TypeBtn = nullptr;

    char currentSymbol = 'S';
    OpponentMode oppMode = OpponentMode::SMART_AI;
    std::shared_ptr<SUSBoard> board;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
};

SUSGuiState g_state;

std::string getEditText(HWND editHwnd, const std::string& fallback) {
    if (!editHwnd) return fallback;
    int len = GetWindowTextLengthA(editHwnd);
    if (len <= 0) return fallback;
    std::string buf(static_cast<size_t>(len) + 1, '\0');
    GetWindowTextA(editHwnd, &buf[0], len + 1);
    buf.resize(static_cast<size_t>(len));

    size_t first = buf.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return fallback;
    size_t last = buf.find_last_not_of(" \t\r\n");
    return buf.substr(first, last - first + 1);
}

bool isGameOver() {
    return !g_state.board || g_state.board->get_n_moves() >= 9;
}

int getCurrentTurnIndex() {
    if (!g_state.board) return 0;
    return static_cast<int>(g_state.board->get_n_moves() % 2);
}

std::string buildStatusText() {
    if (!g_state.board) {
        return "Ready";
    }

    std::string p1Name = getEditText(g_state.p1NameEdit, "Player 1");
    std::string defaultP2 = (g_state.oppMode == OpponentMode::SMART_AI) ? "Smart AI" : "Random";
    std::string p2Name = getEditText(g_state.p2NameEdit, defaultP2);

    int sScore = g_state.board->get_score_symbol('S');
    int uScore = g_state.board->get_score_symbol('U');
    std::string scores = " | S: " + std::to_string(sScore) +
                         " | U: " + std::to_string(uScore);

    if (isGameOver()) {
        int p1Score = g_state.board->get_score_symbol(g_state.players[0]->get_symbol());
        int p2Score = g_state.board->get_score_symbol(g_state.players[1]->get_symbol());
        std::string result;
        if (p1Score > p2Score) {
            result = p1Name + " Wins!";
        } else if (p2Score > p1Score) {
            result = p2Name + " Wins!";
        } else {
            result = "Draw!";
        }
        return result + scores;
    }

    int turnIdx = getCurrentTurnIndex();
    std::string turnName = (turnIdx == 0) ? p1Name : p2Name;
    return "Turn: " + turnName + " | Pick: " + std::string(1, g_state.currentSymbol) + scores;
}

void refreshBoardUI() {
    if (!g_state.board) return;

    auto matrix = g_state.board->get_display_matrix();
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char ch = matrix[r][c];
            std::string txt = (ch == ' ') ? "" : std::string(1, ch);
            SetWindowTextA(g_state.cellButtons[r][c], txt.c_str());
        }
    }

    std::string symText = std::string("Symbol: ") + g_state.currentSymbol;
    SetWindowTextA(g_state.symbolBtn, symText.c_str());

    std::string oppText = (g_state.oppMode == OpponentMode::SMART_AI)
                              ? "Opponent: Smart AI"
                              : "Opponent: Random";
    SetWindowTextA(g_state.p2TypeBtn, oppText.c_str());

    SetWindowTextA(g_state.statusLabel, buildStatusText().c_str());
}

void advanceNonHumanTurns() {
    while (!isGameOver()) {
        int turnIdx = getCurrentTurnIndex();
        auto currentPlayer = g_state.players[turnIdx];
        if (!currentPlayer || currentPlayer->get_type() == bgf::PlayerType::HUMAN) {
            break;
        }

        auto aiMove = currentPlayer->choose_move();
        if (!aiMove.has_value() || !g_state.board->update_board(*aiMove)) {
            break;
        }
    }
    refreshBoardUI();
}

void startNewGame() {
    g_state.board = std::make_shared<SUSBoard>('S', 'U');

    std::string p1Name = getEditText(g_state.p1NameEdit, "Player 1");
    std::string defaultP2 = (g_state.oppMode == OpponentMode::SMART_AI) ? "Smart AI" : "Random";
    std::string p2Name = getEditText(g_state.p2NameEdit, defaultP2);

    g_state.players[0] = std::make_shared<bgf::Player<char>>(p1Name, 'S', bgf::PlayerType::HUMAN);

    if (g_state.oppMode == OpponentMode::SMART_AI) {
        g_state.players[1] = std::make_shared<SUSSmartAI>(p2Name, 'U');
    } else {
        g_state.players[1] = std::make_shared<bgf::RandomPlayer<char>>(p2Name, 'U');
    }

    for (auto& p : g_state.players) {
        if (p) {
            p->set_board_ptr(g_state.board.get());
        }
    }

    g_state.currentSymbol = 'S';
    refreshBoardUI();
    advanceNonHumanTurns();
}

void handleCellClick(int r, int c) {
    if (isGameOver()) {
        MessageBoxA(g_state.hwnd, "Game is over! Click New Game to play again.", "SUS", MB_OK | MB_ICONINFORMATION);
        return;
    }

    int turnIdx = getCurrentTurnIndex();
    auto currentPlayer = g_state.players[turnIdx];
    if (!currentPlayer || currentPlayer->get_type() != bgf::PlayerType::HUMAN) {
        return;
    }

    bgf::Move<char> move(r, c, g_state.currentSymbol);
    if (!g_state.board->update_board(move)) {
        MessageBoxA(g_state.hwnd, "Invalid move! Choose an empty cell.", "SUS", MB_OK | MB_ICONWARNING);
        return;
    }

    refreshBoardUI();
    advanceNonHumanTurns();
}

LRESULT CALLBACK SUSWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_state.hwnd = hwnd;

            CreateWindowA("STATIC", "P1:", WS_CHILD | WS_VISIBLE | SS_LEFT,
                          20, 14, 28, 22, hwnd, nullptr, nullptr, nullptr);
            g_state.p1NameEdit = CreateWindowA("EDIT", "Player 1",
                          WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                          50, 12, 115, 24, hwnd, reinterpret_cast<HMENU>(ID_EDT_P1_NAME), nullptr, nullptr);

            g_state.p2TypeBtn = CreateWindowA("BUTTON", "Opponent: Smart AI",
                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          175, 11, 145, 26, hwnd, reinterpret_cast<HMENU>(ID_BTN_P2_TYPE), nullptr, nullptr);

            CreateWindowA("STATIC", "P2:", WS_CHILD | WS_VISIBLE | SS_LEFT,
                          330, 14, 28, 22, hwnd, nullptr, nullptr, nullptr);
            g_state.p2NameEdit = CreateWindowA("EDIT", "Smart AI",
                          WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                          360, 12, 120, 24, hwnd, reinterpret_cast<HMENU>(ID_EDT_P2_NAME), nullptr, nullptr);

            g_state.statusLabel = CreateWindowA(
                "STATIC", "Loading...",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 46, 460, 24,
                hwnd, reinterpret_cast<HMENU>(ID_LBL_STATUS), nullptr, nullptr
            );

            int gridOffsetX = 105;
            int gridOffsetY = 78;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    int id = ID_CELL_BASE + (r * 3 + c);
                    g_state.cellButtons[r][c] = CreateWindowA(
                        "BUTTON", "",
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        gridOffsetX + c * 90, gridOffsetY + r * 90, 80, 80,
                        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr
                    );
                }
            }

            g_state.symbolBtn = CreateWindowA(
                "BUTTON", "Symbol: S",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                105, 358, 125, 35,
                hwnd, reinterpret_cast<HMENU>(ID_BTN_SYMBOL), nullptr, nullptr
            );

            g_state.newGameBtn = CreateWindowA(
                "BUTTON", "New Game",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                250, 358, 125, 35,
                hwnd, reinterpret_cast<HMENU>(ID_BTN_NEWGAME), nullptr, nullptr
            );

            startNewGame();
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 9) {
                int idx = id - ID_CELL_BASE;
                handleCellClick(idx / 3, idx % 3);
                return 0;
            }
            if (id == ID_BTN_SYMBOL) {
                g_state.currentSymbol = (g_state.currentSymbol == 'S') ? 'U' : 'S';
                refreshBoardUI();
                return 0;
            }
            if (id == ID_BTN_P2_TYPE) {
                if (g_state.oppMode == OpponentMode::SMART_AI) {
                    g_state.oppMode = OpponentMode::RANDOM_AI;
                    SetWindowTextA(g_state.p2NameEdit, "Random");
                } else {
                    g_state.oppMode = OpponentMode::SMART_AI;
                    SetWindowTextA(g_state.p2NameEdit, "Smart AI");
                }
                refreshBoardUI();
                return 0;
            }
            if (id == ID_BTN_NEWGAME) {
                startNewGame();
                return 0;
            }
            if (id == ID_EDT_P1_NAME || id == ID_EDT_P2_NAME) {
                if (HIWORD(wParam) == EN_CHANGE) {
                    refreshBoardUI();
                    return 0;
                }
            }
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* className = "SUSWin32Class";

    WNDCLASSA wc{};
    wc.lpfnWndProc = SUSWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        className,
        "SUS Game - Win32 GUI",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 510, 450,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return static_cast<int>(msg.wParam);
}
