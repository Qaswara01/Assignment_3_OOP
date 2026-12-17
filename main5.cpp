#include "BoardGame_Framework.h"
#include "Diamond_Tice_Tac_Toe.h"
#include <iostream>
#include<limits>
using namespace std;

void play_Diamond() {
    auto ui = make_shared<DiamondConsoleUI>();
    auto board = make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1.play_Diamond_Tice_Tac_Toe (7x7)\n"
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
            play_Diamond();
            break;
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}