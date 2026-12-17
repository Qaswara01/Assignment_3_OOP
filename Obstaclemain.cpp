#include "obstacles.h"
#include <iostream>
#include <memory>
#include "BoardGame_Framework.h"

int main() {
    auto board = std::make_shared<obs_Board>();
    auto ui = std::make_shared<ObstaclesUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    return 0;
}