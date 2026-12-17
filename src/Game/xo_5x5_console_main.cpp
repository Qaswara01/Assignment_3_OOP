#include <memory>
#include "game3_5x5.h"

int main() {
    auto board = std::make_shared<XOBoard>();
    auto ui = std::make_shared<XOConsoleUI>();
    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
    return 0;
}