// ============================================================================
// Diamond_Windows.cpp
// نقطة البداية للنسخة الرسومية من لعبة Diamond Tic-Tac-Toe.
// بدل main بتاعة الكونسول، ويندوز بيبدأ من WinMain.
// ============================================================================
#include "Game_Window.h"
#include "Diamond_Tice_Tac_Toe.h"

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    GameConfig cfg;
    cfg.title = "Diamond Tic-Tac-Toe";
    cfg.rules =
        "Board: a diamond made of 25 cells.\n"
        "Players take turns placing X or O in an empty cell.\n\n"
        "You win by completing a line of 3 AND a line of 4\n"
        "in different directions (they may share one mark).\n"
        "If all 25 cells are full and nobody won, it is a draw.";

    cfg.rows = 7;
    cfg.cols = 7;
    cfg.blockedChar = '#';      // الخانات اللي برة الماسة بترجع بالعلامة دي

    // دالة بتعمل لوحة الماسة
    cfg.makeBoard = [] {
        return std::make_shared<DiamondBoard>();
    };

    // دالة بتعمل اللاعب الذكي بتاع الماسة
    cfg.makeSmartPlayer = [](const std::string& name, char symbol) {
        return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
    };

    return runGameWindow(hInst, nCmdShow, cfg);
}
