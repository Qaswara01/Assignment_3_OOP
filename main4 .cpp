#include "BoardGame_Framework.h"
#include "Misere_Tice_Tac_Toe.h"
#include <iostream>
#include<limits>
using namespace std;

void play_Inverse_XO() {
    auto ui = make_shared<Inverse_XOConsoleUI>();
    auto board = make_shared<Inverse_XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. play_Inverse_XO (3x3)\n"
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
        case 1:play_Inverse_XO();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}