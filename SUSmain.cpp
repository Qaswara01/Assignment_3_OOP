#include "BoardGame_Framework.h"
#include "SUS.h"
#include <iostream>

int main() {
    std::cout << "Welcome to the SUS Game!\n";
  
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    int s1 = board->get_score_symbol(players[0]->get_symbol());
    int s2 = board->get_score_symbol(players[1]->get_symbol());
    std::cout << "\n" << players[0]->get_name() << " scores " << s1 << "\n";
    std::cout << players[1]->get_name() << " scores " << s2 << "\n";
    if (s1 > s2) {
        std::cout << players[0]->get_name() << " wins!\n";
    } else if (s2 > s1) {
        std::cout << players[1]->get_name() << " wins!\n";
    } else {
        std::cout << "Draw\n";
    }

    return 0;

  
}

    

