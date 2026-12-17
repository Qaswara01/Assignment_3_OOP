#include "BoardGame_Framework.h"
#include "Tic-tac-toe_game_4.h"
#include <cstdlib>
#include <ctime>
#include <memory>

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    auto board = std::make_shared<wordBoard>();
    auto ui = std::make_shared<wordConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
    return 0;
}