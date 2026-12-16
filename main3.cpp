#include "BoardGame_Framework.h"
#include "Memory_Tice-tac-toe.h"
#include <iostream>
#include <limits>
#include "Numerical_Game.h"
#include "XO_Game.h"
#include "SUS.h"
#include "FourInRow.h"
#include "game_3.h"
#include"Tic-tac-toe_game_4.h"
using namespace std;

void play_Tice_tac_toe() {
    auto ui = make_shared<Tice_tac_toeConsoleUI>();
    auto board = make_shared<Tice_tac_toeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_Numerical() {
    auto board = make_shared<Num_Board>();
    auto ui = make_shared<Num_UI>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> engine(board, players, ui);
    engine.run();
}
void play_XO() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_SUS() {
    cout << "\n"<<"Welcome to the SUS Game!\n";
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();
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

    return ;
}
void play_FourInRow() {
    auto board = make_shared<FourInRowBoard>();
    auto ui = make_shared<FourInRowConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory Tice_tac_toe (3x3)\n"
            << "2. Numerical(3x3)\n"
            << "3. XO (3x3)\n"
            << "4. SUS (3x3)\n"
            << "5. Four In a Row (6x7)\n"
            <<"6.Tic-tac-toe_word(3x3)\n"
            <<"7.Tice_tac_toe (5x5)\n\n";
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
            play_Numerical();
            break;}
        case 3:
            play_XO();
            break;
        case 4:
        play_SUS();
            break;
        case 5:
        play_FourInRow();
        break;
             case 6:
                 { auto ui = make_shared<XOConsoleUI>();
            auto board = make_shared<XOBoard>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
        break;}
             case 7:
                 {
                     auto ui = make_shared<wordConsoleUI>();
            auto board = make_shared<wordBoard>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> game(board, players, ui);
            //bgf::GameEngine<char> game(board, players, ui);

            game.run();
            break;
                 }
   
     
            case 0:
            cout << "Exiting the program.\n";
            return 0;

        default:
            cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
