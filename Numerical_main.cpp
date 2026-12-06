#include "Numerical_Game.h"

int main() {
    auto board = make_shared<Num_Board>();
    auto ui = make_shared<Num_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
    return 0;
}