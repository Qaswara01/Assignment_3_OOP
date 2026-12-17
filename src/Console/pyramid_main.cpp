#include <iostream>
#include "BoardGame_Framework.h"
#include "pyramid.h"
using namespace std;

int main(){
    auto ui = make_shared<New_UI>();
    auto board = make_shared<New_Board>();
    auto players = ui -> setup_players();
    bgf::GameEngine<char> game (board, players, ui);
    game.run();
    return 0;
}
