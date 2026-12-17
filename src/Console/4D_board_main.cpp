#include "BoardGame_Framework.h"
#include "4D_board_game.h"
#include <memory>
using namespace std;

int main() {
    auto board = std::make_shared<fourD_Board>();
    auto ui = std::make_shared<fourD_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    return 0;
}
