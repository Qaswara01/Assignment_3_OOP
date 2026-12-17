#include <iostream>
#include <memory>
#include "BoardGame_Framework.h"
#include "pyramid.h"
using namespace std;

int main() {
    auto ui = std::make_shared<pyramid_UI>();
    auto board = std::make_shared<pyramid_Board>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    return 0;
}
