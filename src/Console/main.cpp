#include <iostream>
#include <limits>
#include <memory>
#include <cstdlib>
#include <ctime>

#include "BoardGame_Framework.h"
#include "SUS.h"
#include "FourInRow.h"
#include "game3_5x5.h"
#include "Misere_Tice_Tac_Toe.h"
#include "Diamond_Tice_Tac_Toe.h"
#include "4D_board_game.h"
#include "pyramid.h"
#include "Numerical_Game.h"
#include "Obstacles.h"
#include "Memory_Tice-tac-toe.h"
#include "Tic-tac-toe_game_4.h"

using namespace std;

int main() {
    std::srand(static_cast<unsigned>(std::time(NULL)));

    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS (3x3)\n"
            << "2. Four-in-a-row\n"
            << "3. Tic-Tac-Toe (5x5)\n"
            << "4. Word Tic-Tac-Toe (3x3)\n"
            << "5. Misere Tic-Tac-Toe\n"
            << "6. Diamond Tic-Tac-Toe\n"
            << "7. 4x4 Tic-Tac-Toe\n"
            << "8. Pyramid Tic-Tac-Toe\n"
            << "9. Numerical Tic-Tac-Toe (Group)\n"
            << "10. Obstacles Tic-Tac-Toe (Group)\n"
            << "11. Memory Tic-Tac-Toe (Group)\n"
            << "0. Exit\n"
            << "==============================\n"
            << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1: {
            auto board = make_shared<SUSBoard>('S', 'U');
            auto ui = make_shared<SUSConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 2: {
            auto board = make_shared<FourInRowBoard>();
            auto ui = make_shared<FourInRowConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 3: {
            auto board = make_shared<XOBoard>();
            auto ui = make_shared<XOConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 4: {
            auto board = make_shared<wordBoard>();
            auto ui = make_shared<wordConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 5: {
            auto board = make_shared<Inverse_XOBoard>();
            auto ui = make_shared<Inverse_XOConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 6: {
            auto board = make_shared<DiamondBoard>();
            auto ui = make_shared<DiamondConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 7: {
            auto board = make_shared<fourD_Board>();
            auto ui = make_shared<fourD_UI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 8: {
            auto board = make_shared<pyramid_Board>();
            auto ui = make_shared<pyramid_UI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 9: {
            auto board = make_shared<Num_Board>();
            auto ui = make_shared<Num_UI>();
            auto players = ui->setup_players();
            bgf::GameEngine<int> game(board, players, ui);
            game.run();
            break;
        }
        case 10: {
            auto board = make_shared<obs_Board>();
            auto ui = make_shared<ObstaclesUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        case 11: {
            auto board = make_shared<Tice_tac_toeBoard>();
            auto ui = make_shared<Tice_tac_toeConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            game.run();
            break;
        }
        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
