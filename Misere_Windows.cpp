// ============================================================================
// Misere_Windows.cpp
// نقطة البداية للنسخة الرسومية من لعبة Misere (Inverse) Tic-Tac-Toe.
// ============================================================================
#include "Game_Window.h"
#include "Misere_Tice_Tac_Toe.h"

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    GameConfig cfg;
    cfg.title = "Misere Tic-Tac-Toe";
    cfg.rules =
        "Board: 3x3.\n"
        "Players take turns placing X or O in an empty cell.\n\n"
        "Be careful: the player who completes a line of three\n"
        "of his own marks LOSES.\n"
        "If the board fills up with no line, it is a draw.";

    cfg.rows = 3;
    cfg.cols = 3;
    cfg.blockedChar = 0;        // كل الخانات شغالة، مفيش خانات محجوبة

    cfg.makeBoard = [] {
        return std::make_shared<Inverse_XOBoard>();
    };

    cfg.makeSmartPlayer = [](const std::string& name, char symbol) {
        return std::make_shared<Inverse_XOMinimaxPlayer>(name, symbol);
    };

    return runGameWindow(hInst, nCmdShow, cfg);
}
