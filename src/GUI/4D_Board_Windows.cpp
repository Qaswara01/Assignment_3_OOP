#ifndef NOMINMAX
#define NOMINMAX          
#endif
#include <windows.h>     
#include <algorithm>
#include "4D_board.h"

enum { ID_NAME_X = 101, ID_NAME_O, ID_TYPE_X, ID_TYPE_O, ID_NEW, ID_RULES };
const int CELL = 100, LEFT = 40, TOP = 40, AI_TIMER = 1, AI_DELAY = 500;

static std::shared_ptr<New_Board> board;
static std::unique_ptr<bgf::GameEngine<char>> game;
static HWND nameBox[2], typeBox[2];
static HFONT uiFont, tokenFont;
static int selRow = -1, selCol = -1;

static HWND add(HWND parent, const char* cls, const char* text, DWORD style,
                int x, int y, int w, int h, int id = 0) {
    HWND c = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             parent, (HMENU)(INT_PTR)id, GetModuleHandleA(nullptr), nullptr);
    SendMessageA(c, WM_SETFONT, (WPARAM)uiFont, TRUE);
    return c;
}

static std::shared_ptr<bgf::Player<char>> make_player(int i) {
    char symbol = i == 0 ? 'X' : 'O';
    char buf[64] = {};
    GetWindowTextA(nameBox[i], buf, sizeof(buf));
    std::string name = buf[0] ? buf : std::string("Player ") + symbol;
    switch (SendMessageA(typeBox[i], CB_GETCURSEL, 0, 0)) {
    case 1:  return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    case 2:  return std::make_shared<AIPlayer>(name, symbol);
    default: return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }
}


static bool in_line(int r, int c, char s) {
    const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };
    for (auto& d : dirs)
        for (int start = -2; start <= 0; ++start) {
            int k = 0;
            for (; k < 3; ++k) {
                int y = r + (start + k) * d[0], x = c + (start + k) * d[1];
                if (!board->in_bounds(y, x) || board->get_cell(y, x) != s) break;
            }
            if (k == 3) return true;
        }
    return false;
}


static void advance(HWND hwnd) {
    InvalidateRect(hwnd, nullptr, FALSE);
    UpdateWindow(hwnd);
    if (game->get_status() == bgf::GameStatus::IN_PROGRESS) {
        if (game->get_current_player().get_type() != bgf::PlayerType::HUMAN)
            SetTimer(hwnd, AI_TIMER, AI_DELAY, nullptr);
        return;
    }
    std::string msg = game->get_status_message();
    if (game->get_status() == bgf::GameStatus::DRAW)
        msg += board->get_n_moves() >= 100 ? " The 100-move limit was reached."
                                           : " The next player cannot move.";
    MessageBoxA(hwnd, msg.c_str(), "Game over", MB_OK | MB_ICONINFORMATION);
}

static void new_game(HWND hwnd) {
    KillTimer(hwnd, AI_TIMER);
    selRow = selCol = -1;
    board = std::make_shared<New_Board>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players{ make_player(0), make_player(1) };
    game = std::make_unique<bgf::GameEngine<char>>(board, players);
    advance(hwnd);
}

static void click(HWND hwnd, int px, int py) {
    if (!game || game->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    const auto& p = game->get_current_player();
    if (p.get_type() != bgf::PlayerType::HUMAN || px < LEFT || py < TOP) return;
    int r = (py - TOP) / CELL, c = (px - LEFT) / CELL;
    if (!board->in_bounds(r, c)) return;

    if (board->get_cell(r, c) == p.get_symbol()) {
        selRow = r; selCol = c;
    } else if (selRow >= 0) {
        bgf::Move<char> m(r, c, p.get_symbol(), selRow, selCol);
        if (!game->submit_move(m)) { MessageBeep(MB_ICONWARNING); return; }
        selRow = selCol = -1;
        advance(hwnd);
        return;
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

static void paint(HWND hwnd, HDC dc) {
    RECT all;
    GetClientRect(hwnd, &all);
    FillRect(dc, &all, GetSysColorBrush(COLOR_BTNFACE));
    SetBkMode(dc, TRANSPARENT);

    bool running = game && game->get_status() == bgf::GameStatus::IN_PROGRESS;
    bool won = game && game->get_status() == bgf::GameStatus::WIN;
    char turn = game ? game->get_current_player().get_symbol() : 0;

    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) {
            RECT cell{ LEFT + c * CELL, TOP + r * CELL, LEFT + (c + 1) * CELL, TOP + (r + 1) * CELL };
            char s = board->get_cell(r, c);

            COLORREF bg = RGB(255, 255, 255);
            if (r == selRow && c == selCol) bg = RGB(255, 225, 120);
            else if (selRow >= 0 && s == '.' && abs(r - selRow) + abs(c - selCol) == 1)
                bg = RGB(200, 240, 200);                      
            else if (won && s == turn && in_line(r, c, s)) bg = RGB(150, 225, 150);

            HBRUSH brush = CreateSolidBrush(bg);
            FillRect(dc, &cell, brush);
            DeleteObject(brush);
            FrameRect(dc, &cell, (HBRUSH)GetStockObject(GRAY_BRUSH));

            if (s != '.') {
                SelectObject(dc, tokenFont);
                SetTextColor(dc, s == 'X' ? RGB(200, 50, 50) : RGB(30, 90, 180));
                DrawTextA(dc, &s, 1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }

    SelectObject(dc, uiFont);
    SetTextColor(dc, RGB(0, 0, 0));
    for (int i = 0; i < 4; ++i) {                           
        char n = char('0' + i);
        TextOutA(dc, LEFT + i * CELL + CELL / 2 - 4, TOP - 24, &n, 1);
        TextOutA(dc, LEFT - 20, TOP + i * CELL + CELL / 2 - 9, &n, 1);
    }

    std::string status = "Choose the players, then press New game.";
    if (running) {
        const auto& p = game->get_current_player();
        status = p.get_name() + " (" + p.get_symbol() + ") to move";
        status += p.get_type() == bgf::PlayerType::HUMAN
            ? ": click your token, then a green square." : "...";
    } else if (game) {
        status = game->get_status_message();
    }
    RECT line{ LEFT, TOP + 4 * CELL + 12, all.right - 20, TOP + 4 * CELL + 36 };
    DrawTextA(dc, status.c_str(), -1, &line, DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
    std::string count = "Moves: " + std::to_string(board->get_n_moves()) + " / 100";
    TextOutA(dc, LEFT, TOP + 4 * CELL + 40, count.c_str(), (int)count.size());
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        for (int i = 0; i < 2; ++i) {
            int y = TOP + i * 110;
            const char* symbol = i == 0 ? "Player X (moves first)" : "Player O";
            add(hwnd, "STATIC", symbol, 0, 470, y, 200, 20);
            nameBox[i] = add(hwnd, "EDIT", i == 0 ? "Player X" : "Player O",
                             WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 470, y + 24, 200, 26, ID_NAME_X + i);
            SendMessageA(nameBox[i], EM_SETLIMITTEXT, 63, 0);
            typeBox[i] = add(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP,
                             470, y + 58, 200, 120, ID_TYPE_X + i);
            for (const char* t : { "Human", "Random Computer", "Smart AI" })
                SendMessageA(typeBox[i], CB_ADDSTRING, 0, (LPARAM)t);
            SendMessageA(typeBox[i], CB_SETCURSEL, 0, 0);
        }
        add(hwnd, "BUTTON", "New game", BS_DEFPUSHBUTTON | WS_TABSTOP, 470, 270, 200, 36, ID_NEW);
        add(hwnd, "BUTTON", "Rules", WS_TABSTOP, 470, 316, 200, 36, ID_RULES);
        add(hwnd, "STATIC", "Player changes apply when you press New game.",
            0, 470, 366, 200, 44);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wp) == ID_NEW || LOWORD(wp) == IDOK) new_game(hwnd);
        else if (LOWORD(wp) == ID_RULES)
            MessageBoxA(hwnd,
                "Each player has four tokens. X moves first.\n\n"
                "On your turn, move one of your tokens one square up, down, left or right "
                "into an empty square. No diagonal moves or jumps.\n\n"
                "Win by lining up three of your tokens in a row, column or diagonal.\n\n"
                "The game is a draw after 100 moves, or if the next player cannot move.",
                "Rules", MB_OK);
        return 0;

    case WM_LBUTTONDOWN:
        click(hwnd, (short)LOWORD(lp), (short)HIWORD(lp));
        return 0;

    case WM_TIMER:
        KillTimer(hwnd, AI_TIMER);
        if (game && game->step_ai()) advance(hwnd);
        return 0;

    case WM_ERASEBKGND:
        return 1;                                             

    case WM_PAINT: {                                          
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        HGDIOBJ oldFont = SelectObject(mem, uiFont);
        paint(hwnd, mem);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldFont);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    board = std::make_shared<New_Board>();
    uiFont = CreateFontA(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                         CLEARTYPE_QUALITY, 0, "Segoe UI");
    tokenFont = CreateFontA(-64, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                            CLEARTYPE_QUALITY, 0, "Segoe UI");

    WNDCLASSA wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "Board4x4";
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r{ 0, 0, 700, 520 };
    AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "4x4 Tic-Tac-Toe", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                                nullptr, nullptr, inst, nullptr);
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        if (IsDialogMessageA(hwnd, &msg)) continue;          
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    DeleteObject(uiFont);
    DeleteObject(tokenFont);
    return 0;
}
