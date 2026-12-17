#include "BoardGame_Framework.h"
#include "4D_board.h"
using namespace std;

int main(){
    auto board = make_shared<New_Board>();
    auto ui = make_shared<New_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
