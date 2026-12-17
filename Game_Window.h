#pragma once
// ============================================================================
// Game_Window.h
// نافذة رسومية عامة (Windows) تشتغل مع أي لعبة مبنية على إطار الألعاب.
// الفكرة: الحكم (GameEngine) وقواعد اللعبة ما بيتغيروش خالص، واللي بيتغير
// هو الشكل بس: أزرار بدل الكتابة على الشاشة السودا.
// الدالتين المهمتين من الإطار: submit_move (حركة اللاعب) و step_ai (حركة الكمبيوتر).
// ============================================================================

// لازم نجيب ملف الإطار الأول، وبعدين ملف ويندوز.
#include "BoardGame_Framework.h"

#ifdef UNICODE
#undef UNICODE
#endif
#ifdef _UNICODE
#undef _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX            // عشان ويندوز ما يبوّظش الدوال min و max
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// إعدادات اللعبة: كل لعبة بتملّي الحاجات دي وبس
// ---------------------------------------------------------------------------
struct GameConfig {
    std::string title;      // عنوان النافذة
    std::string rules;      // نص القواعد اللي يظهر في زرار Rules
    int rows = 3;           // عدد الصفوف
    int cols = 3;           // عدد الأعمدة
    char blockedChar = 0;   // الحرف اللي اللوحة بترجّعه للخانة اللي برة الشكل (صفر = مفيش)

    // دالة بتعمل لوحة جديدة للعبة
    std::function<std::shared_ptr<bgf::Board<char>>()> makeBoard;
    // دالة بتعمل اللاعب الذكي بتاع اللعبة
    std::function<std::shared_ptr<bgf::Player<char>>(const std::string&, char)> makeSmartPlayer;
};

namespace gw {

// أرقام ثابتة
constexpr int CELL = 64;            // حجم الخانة بالبكسل
constexpr int MARGIN = 12;          // الهامش
constexpr int COL_W = 210;          // عرض عمود بيانات اللاعب
constexpr int ID_NEW = 100;         // رقم زرار لعبة جديدة
constexpr int ID_RULES = 101;       // رقم زرار القواعد
constexpr int ID_CELL0 = 1000;      // رقم أول خانة (الباقي بعده بالترتيب)
constexpr UINT_PTR TIMER_AI = 1;    // رقم المؤقت اللي بيحرّك الكمبيوتر

// كل حاجة النافذة محتاجاها بنخزنها هنا
struct State {
    GameConfig cfg;
    std::unique_ptr<bgf::GameEngine<char>> engine;   // الحكم

    HWND hwnd = nullptr;
    HWND nameEdit[2] = { nullptr, nullptr };   // خانتين كتابة الأسماء
    HWND typeBox[2] = { nullptr, nullptr };    // قايمتين نوع اللاعب
    HWND status = nullptr;                     // سطر الحالة
    HWND moves = nullptr;                      // عداد الحركات
    std::vector<HWND> cells;                   // أزرار الخانات
    std::vector<char> shown;                   // اللي مكتوب على كل خانة حاليًا

    HFONT fontNormal = nullptr;
    HFONT fontBig = nullptr;

    int clientW = 0;
    int clientH = 0;
    int boardX = 0;
    int boardY = 0;
    bool overShown = false;                    // هل رسالة النهاية ظهرت؟
};

inline State state;

// ---------------------------------------------------------------------------
// دوال مساعدة صغيرة
// ---------------------------------------------------------------------------

// بتقرا النص المكتوب جوه أي عنصر في النافذة
inline std::string readText(HWND h) {
    char buf[256];
    GetWindowTextA(h, buf, 256);
    return std::string(buf);
}

// بتعمل عنصر جديد (زرار، نص، خانة كتابة...) وتظبط له الخط
inline HWND makeControl(const char* className, const char* text, DWORD style,
                        int x, int y, int w, int h, HWND parent, int id) {
    HWND ctrl = CreateWindowExA(0, className, text, WS_CHILD | WS_VISIBLE | style,
                                x, y, w, h, parent, (HMENU)(INT_PTR)id,
                                GetModuleHandleA(nullptr), nullptr);
    SendMessageA(ctrl, WM_SETFONT, (WPARAM)state.fontNormal, TRUE);
    return ctrl;
}

// بتعمل اللاعب رقم i (٠ = X ، ١ = O) حسب اللي المستخدم اختاره
inline std::shared_ptr<bgf::Player<char>> makePlayer(int i) {
    char symbol = (i == 0) ? 'X' : 'O';
    std::string name = readText(state.nameEdit[i]);
    if (name.empty()) name = (i == 0) ? "Player X" : "Player O";

    int type = (int)SendMessageA(state.typeBox[i], CB_GETCURSEL, 0, 0);
    if (type == 1) return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == 2) return state.cfg.makeSmartPlayer(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

// بتحدّث الشاشة كلها من حالة اللوحة الحالية
inline void refresh() {
    if (!state.engine) return;

    const bgf::Board<char>& board = state.engine->get_board();
    std::vector<std::vector<char>> matrix = board.get_display_matrix();

    for (int r = 0; r < state.cfg.rows; ++r) {
        for (int c = 0; c < state.cfg.cols; ++c) {
            int idx = r * state.cfg.cols + c;
            char ch = matrix[r][c];
            state.shown[idx] = ch;
            bool blocked = (state.cfg.blockedChar != 0 && ch == state.cfg.blockedChar);
            ShowWindow(state.cells[idx], blocked ? SW_HIDE : SW_SHOW);
            InvalidateRect(state.cells[idx], nullptr, TRUE);
        }
    }

    // سطر الحالة: الدور على مين، أو نتيجة اللعبة
    std::string text;
    if (state.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
        const bgf::Player<char>& p = state.engine->get_current_player();
        text = "Turn: " + p.get_name() + " (";
        text += p.get_symbol();
        text += ")";
    } else {
        text = state.engine->get_status_message();
    }
    SetWindowTextA(state.status, text.c_str());

    std::string movesText = "Moves: " + std::to_string(board.get_n_moves());
    SetWindowTextA(state.moves, movesText.c_str());

    RedrawWindow(state.hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

// لو اللعبة خلصت: بتظهر رسالة النتيجة مرة واحدة
inline void checkGameOver() {
    if (!state.engine) return;
    if (state.engine->get_status() == bgf::GameStatus::IN_PROGRESS) return;
    if (state.overShown) return;

    state.overShown = true;
    refresh();
    std::string msg = state.engine->get_status_message();
    MessageBoxA(state.hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
}

// لعبة جديدة: لوحة جديدة + لاعبين جداد + حكم جديد
inline void newGame() {
    std::shared_ptr<bgf::Board<char>> board = state.cfg.makeBoard();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = { makePlayer(0), makePlayer(1) };
    state.engine = std::make_unique<bgf::GameEngine<char>>(board, players);
    state.overShown = false;
    refresh();
}

// لما اللاعب يدوس على خانة
inline void onCellClick(int idx) {
    if (!state.engine) return;
    if (state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;

    const bgf::Player<char>& current = state.engine->get_current_player();
    if (current.get_type() != bgf::PlayerType::HUMAN) return;   // ده دور الكمبيوتر

    int r = idx / state.cfg.cols;
    int c = idx % state.cfg.cols;
    bgf::Move<char> move(r, c, current.get_symbol());

    if (!state.engine->submit_move(move)) {
        SetWindowTextA(state.status, "Invalid move, try another cell.");
        return;
    }
    refresh();
    checkGameOver();
}

// بيتنفذ كل نص ثانية تقريبًا: لو دور الكمبيوتر بيلعب
inline void onTimer() {
    if (!state.engine) return;
    if (state.engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    if (state.engine->get_current_player().get_type() == bgf::PlayerType::HUMAN) return;

    SetWindowTextA(state.status, "Computer is thinking...");
    UpdateWindow(state.status);
    state.engine->step_ai();
    refresh();
    checkGameOver();
}

// بتعمل كل عناصر النافذة
inline void createControls(HWND hwnd) {
    state.hwnd = hwnd;

    state.fontNormal = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                   DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    state.fontBig = CreateFontA(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

    // عمودين: اللاعب X واللاعب O
    int panelX = (state.clientW - (2 * COL_W + MARGIN)) / 2;
    for (int i = 0; i < 2; ++i) {
        int x = panelX + i * (COL_W + MARGIN);
        const char* label = (i == 0) ? "Player X (moves first)" : "Player O";
        const char* defName = (i == 0) ? "Player X" : "Player O";

        makeControl("STATIC", label, 0, x, 12, COL_W, 20, hwnd, 0);
        state.nameEdit[i] = makeControl("EDIT", defName, WS_BORDER | ES_AUTOHSCROLL,
                                        x, 34, COL_W, 24, hwnd, 200 + i);
        state.typeBox[i] = makeControl("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
                                       x, 64, COL_W, 120, hwnd, 202 + i);
        SendMessageA(state.typeBox[i], CB_ADDSTRING, 0, (LPARAM)"Human");
        SendMessageA(state.typeBox[i], CB_ADDSTRING, 0, (LPARAM)"Random Computer");
        SendMessageA(state.typeBox[i], CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        SendMessageA(state.typeBox[i], CB_SETCURSEL, 0, 0);
    }

    // زرارين: لعبة جديدة + القواعد
    int btnX = (state.clientW - (120 + 8 + 90)) / 2;
    makeControl("BUTTON", "New Game", BS_PUSHBUTTON, btnX, 100, 120, 30, hwnd, ID_NEW);
    makeControl("BUTTON", "Rules", BS_PUSHBUTTON, btnX + 128, 100, 90, 30, hwnd, ID_RULES);

    // أزرار الخانات (بنرسمها بنفسنا عشان نلوّن X و O)
    int total = state.cfg.rows * state.cfg.cols;
    state.cells.assign(total, nullptr);
    state.shown.assign(total, ' ');
    for (int r = 0; r < state.cfg.rows; ++r) {
        for (int c = 0; c < state.cfg.cols; ++c) {
            int idx = r * state.cfg.cols + c;
            state.cells[idx] = makeControl("BUTTON", "", BS_OWNERDRAW,
                                           state.boardX + c * CELL, state.boardY + r * CELL,
                                           CELL, CELL, hwnd, ID_CELL0 + idx);
        }
    }

    // سطر الحالة وعداد الحركات تحت اللوحة
    int belowY = state.boardY + state.cfg.rows * CELL + 10;
    state.status = makeControl("STATIC", "", SS_CENTER, MARGIN, belowY,
                               state.clientW - 2 * MARGIN, 22, hwnd, 0);
    state.moves = makeControl("STATIC", "", SS_CENTER, MARGIN, belowY + 24,
                              state.clientW - 2 * MARGIN, 22, hwnd, 0);

    SetTimer(hwnd, TIMER_AI, 400, nullptr);
    newGame();
}

// بترسم خانة واحدة: خلفية بيضاء + إطار + الحرف (X أحمر و O أزرق)
inline void drawCell(const DRAWITEMSTRUCT* d) {
    int idx = (int)d->CtlID - ID_CELL0;
    if (idx < 0 || idx >= (int)state.shown.size()) return;
    char ch = state.shown[idx];

    RECT rc = d->rcItem;

    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(d->hDC, &rc, white);
    DeleteObject(white);

    HBRUSH gray = CreateSolidBrush(RGB(120, 120, 120));
    FrameRect(d->hDC, &rc, gray);
    DeleteObject(gray);

    if (ch != ' ') {
        COLORREF color = RGB(60, 60, 60);
        if (ch == 'X') color = RGB(200, 30, 30);
        if (ch == 'O') color = RGB(30, 70, 200);

        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, color);
        HFONT old = (HFONT)SelectObject(d->hDC, state.fontBig);
        char text[2] = { ch, 0 };
        DrawTextA(d->hDC, text, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(d->hDC, old);
    }
}

// ---------------------------------------------------------------------------
// دالة استقبال الأحداث: ويندوز بيبعت لها كل ضغطة وكل حركة
// ---------------------------------------------------------------------------
inline LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        createControls(hwnd);
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wp);
        int total = state.cfg.rows * state.cfg.cols;
        if (id == ID_NEW) {
            newGame();
        } else if (id == ID_RULES) {
            MessageBoxA(hwnd, state.cfg.rules.c_str(), "Rules", MB_OK | MB_ICONINFORMATION);
        } else if (id >= ID_CELL0 && id < ID_CELL0 + total) {
            onCellClick(id - ID_CELL0);
        }
        return 0;
    }

    case WM_DRAWITEM:
        drawCell((const DRAWITEMSTRUCT*)lp);
        return TRUE;

    case WM_TIMER:
        onTimer();
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_AI);
        DeleteObject(state.fontNormal);
        DeleteObject(state.fontBig);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

} // namespace gw

// ---------------------------------------------------------------------------
// الدالة اللي كل لعبة بتناديها من WinMain بتاعها
// ---------------------------------------------------------------------------
inline int runGameWindow(HINSTANCE hInst, int nCmdShow, const GameConfig& cfg) {
    gw::state.cfg = cfg;

    // حساب مقاس النافذة
    int boardW = cfg.cols * gw::CELL;
    int panelW = 2 * gw::COL_W + 3 * gw::MARGIN;
    gw::state.clientW = (boardW + 2 * gw::MARGIN > panelW) ? boardW + 2 * gw::MARGIN : panelW;
    gw::state.boardX = (gw::state.clientW - boardW) / 2;
    gw::state.boardY = 145;
    gw::state.clientH = gw::state.boardY + cfg.rows * gw::CELL + 10 + 24 + 22 + gw::MARGIN;

    // تسجيل شكل النافذة
    WNDCLASSA wc = {};
    wc.lpfnWndProc = gw::windowProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "GameWindowClass";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, gw::state.clientW, gw::state.clientH };
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowExA(0, "GameWindowClass", cfg.title.c_str(), style,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                rc.right - rc.left, rc.bottom - rc.top,
                                nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // حلقة الرسايل: النافذة بتفضل مفتوحة لحد ما تتقفل
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
