#include "BoardGame_Framework.h"
#include "Memory_Tice-tac-toe.h"
#include <iostream>
#include <limits>
#include "Numerical_Game.h"
#include "XO_Game.h"
using namespace std;

void play_Tice_tac_toe() {
    auto ui = make_shared<Tice_tac_toeConsoleUI>();
    auto board = make_shared<Tice_tac_toeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_XO() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Tice_tac_toe (3x3)\n"
            << "2. Numerical(3x3)\n"
            << "3. XO (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_Tice_tac_toe();
            break;
        case 2:{
            auto board = make_shared<Num_Board>();
            auto ui = make_shared<Num_UI>();
            auto players = ui->setup_players();
            bgf::GameEngine<int> engine(board, players, ui);
            engine.run();
            break;}
        case 3:
            play_XO();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
