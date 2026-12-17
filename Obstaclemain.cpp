#include "obstacles.h"
#include <iostream>
#include "BoardGame_Framework.h"
int main() {
    auto board = std::make_shared<New_Board>();
    auto ui = std::make_shared<ObstacleUI>();
    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}