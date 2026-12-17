cmake_minimum_required(VERSION 3.16)
project(Assignment3_OOP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -pedantic)
endif()

add_library(bgf_interface INTERFACE)
target_include_directories(bgf_interface INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}
)

# Shared game implementations (no main())
# NOTE: src/Game/XO_Game.cpp defines XOBoard/XOConsoleUI with the same symbols as
# src/Game/game_3_5x5.cpp (5x5 variant used by the console menu). Do not link both together.
set(GAME_LIB_SOURCES
  src/Game/4D_board_game.cpp
  src/Game/FourInRow.cpp
  src/Game/game_3_5x5.cpp
  src/Game/Memory_Tice-tac-toe2.cpp
  src/Game/Numerical_Game.cpp
  src/Game/Obstacles.cpp
  src/Game/pyramid.cpp
  src/Game/SUS.cpp
  src/Console/Tic-tac-toe_game_4.cpp
  Diamond_Tice_Tac_Toe.cpp
  Misere_Tice_Tac_Toe.cpp
)

add_library(game_lib STATIC ${GAME_LIB_SOURCES})
target_link_libraries(game_lib PUBLIC bgf_interface)

# Main console menu
add_executable(games_console src/Console/main.cpp)
target_link_libraries(games_console PRIVATE game_lib)

# Standalone console launchers
add_executable(numerical_console src/Console/Numerical_main.cpp)
target_link_libraries(numerical_console PRIVATE game_lib)

add_executable(pyramid_console src/Console/pyramid_main.cpp)
target_link_libraries(pyramid_console PRIVATE game_lib)

add_executable(fourd_console src/Console/4D_board_main.cpp)
target_link_libraries(fourd_console PRIVATE game_lib)

add_executable(obstacles_console Obstaclemain.cpp)
target_link_libraries(obstacles_console PRIVATE game_lib)

add_executable(xo5x5_console src/Game/xo_5x5_console_main.cpp)
target_link_libraries(xo5x5_console PRIVATE game_lib)

# Root standalone console demos
add_executable(diamond_console main5.cpp Diamond_Tice_Tac_Toe.cpp)
target_link_libraries(diamond_console PRIVATE bgf_interface)

add_executable(misere_console "main4 .cpp" Misere_Tice_Tac_Toe.cpp)
target_link_libraries(misere_console PRIVATE bgf_interface)

# Win32 GUI apps (Windows only)
if(WIN32)
  add_executable(diamond_gui WIN32 Diamond_Windows.cpp Diamond_Tice_Tac_Toe.cpp)
  target_link_libraries(diamond_gui PRIVATE bgf_interface)

  add_executable(misere_gui WIN32 Misere_Windows.cpp Misere_Tice_Tac_Toe.cpp)
  target_link_libraries(misere_gui PRIVATE bgf_interface)

  add_executable(memory_gui WIN32 Memory_TicTacToe_Win32.cpp src/Game/Memory_Tice-tac-toe2.cpp)
  target_link_libraries(memory_gui PRIVATE bgf_interface)

  add_executable(obstacles_gui WIN32 Obstacles_Win32.cpp src/Game/Obstacles.cpp)
  target_link_libraries(obstacles_gui PRIVATE bgf_interface)

  add_executable(numerical_gui WIN32 Numerical_Win32.cpp src/Game/Numerical_Game.cpp)
  target_link_libraries(numerical_gui PRIVATE bgf_interface)

  add_executable(game3_5x5_gui WIN32 src/Game/Game3_5x5_Win32.cpp src/Game/game_3_5x5.cpp)
  target_link_libraries(game3_5x5_gui PRIVATE bgf_interface)

  add_executable(fourinrow_gui WIN32 src/GUI/FourInRow_Win32.cpp src/Game/FourInRow.cpp)
  target_link_libraries(fourinrow_gui PRIVATE bgf_interface)

  add_executable(pyramid_gui WIN32 src/GUI/Pyramid_Windows.cpp src/Game/pyramid.cpp)
  target_link_libraries(pyramid_gui PRIVATE bgf_interface)

  add_executable(fourd_gui WIN32 src/GUI/4D_Board_Windows.cpp src/Game/4D_board_game.cpp)
  target_link_libraries(fourd_gui PRIVATE bgf_interface)

  # src/GUI/SUS_win.cpp exists but is not wired yet (entrypoint/target not confirmed).
endif()
