#include "Numerical_Game.h"
#include <memory>

int main() {
    auto board = std::make_shared<Num_Board>();
    auto ui = std::make_shared<Num_UI>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
    return 0;
}
