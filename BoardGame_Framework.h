#pragma once #include #include #include #include #include #include #include #include #include
#include namespace bgf { template class Board; template class Player; enum class PlayerType
{ HUMAN, RANDOM, AI }; enum class GameStatus { IN_PROGRESS, WIN, LOSE, DRAW }; /**
* @brief Represents a move on the board. * For standard games, only (x, y, symbol) are used
(origin is std::nullopt). * For piece-moving games (like 4x4 Tic-Tac-Toe), origin stores (from_x,
from_y). */ template class Move {
protected: int x; int y; T symbol; std::optional > origin; public: //
	Standard move(no origin) Move(int x, int y, T symbol) : x(x), y(y), symbol(symbol),
		origin(std::nullopt) {
	} // Piece-moving move (with explicit from_x, from_y) Move(int x, int y, T
	symbol, int from_x, int from_y) : x(x), y(y), symbol(symbol), origin(std::make_pair(from_x,
		from_y)) { } // Optional-native constructor Move(int x, int y, T symbol, std::optional> origin) : x(x),
	y(y), symbol(symbol), origin(origin) {} virtual ~Move() = default; int get_x() const { return x; } int
		get_y() const { return y; } T get_symbol() const { return symbol; } std::optional > get_origin() const
	{
		return origin;
	} std::optional get_from_x() const {
		return origin ? std::optional(origin->first) :
			std::nullopt;
	} std::optional get_from_y() const {
		return origin ? std::optional(origin->second) :
			std::nullopt;
	} bool has_origin() const { return origin.has_value(); }
}; /** * @brief Abstract base
class for any game board. */ template class Board {
protected: int rows; int columns; std::vector >
board; int n_moves = 0; public: Board(int rows, int columns, T blank = T{}) : rows(rows),
	columns(columns), board(rows, std::vector(columns, blank)) {
} virtual ~Board() = default; // Core
		 rules(must be implemented by every game) virtual bool update_board(const Move& move) = 0;
		 virtual bool is_win(const Player& player) const = 0; virtual bool is_lose(const Player& player)
			 const {
			 return false;
		 } virtual bool is_draw(const Player& player) const = 0; virtual bool
			 game_is_over(const Player& player) const {
			 return is_win(player) || is_lose(player) ||
				 is_draw(player);
		 } // Optional methods for Smart AI (Minimax/Backtracking) and Random bots
		 virtual bool undo_move(const Move& move) { return false; } virtual std::unique_ptr > clone()
			 const {
			 return nullptr;
		 } virtual std::vector > get_valid_moves(T symbol) const { return {}; } //
		 Override in Memory Tic - Tac - Toe to hide cells on screen while keeping board intact virtual
			 std::vector > get_display_matrix() const { return board; } const std::vector > & get_board_matrix()
			 const {
			 return board;
		 } int get_rows() const { return rows; } int get_columns() const {
			 return
				 columns;
		 } int get_n_moves() const { return n_moves; } T get_cell(int x, int y) const {
			 return
				 board[x][y];
		 } bool in_bounds(int x, int y) const {
			 return x >= 0 && x < rows && y >= 0 && y <
				 columns;
		 }
}; /** * @brief Base Player class. * Human players let the UI gather their move;
Computer/AI players override choose_move(). */ template class Player {
protected: std::string
	name; T symbol; PlayerType type; const Board* boardPtr = nullptr; // Non-owning read-only
pointer to the board public: Player(std::string name, T symbol, PlayerType type) : name(name),
	symbol(symbol), type(type) {
} virtual ~Player() = default; std::string get_name() const {
	return
		name;
} T get_symbol() const { return symbol; } PlayerType get_type() const { return type; } void
set_board_ptr(const Board* b) { boardPtr = b; } const Board* get_board_ptr() const {
	return
		boardPtr;
} // Override in Random or AI subclasses to pick a move automatically virtual
std::optional > choose_move() { return std::nullopt; }
}; /** * @brief Ready-to-use Random
Computer Player. * Works automatically for any game whose board implements
get_valid_moves(). */ template class RandomPlayer : public Player {
private: std::mt19937 rng{
std::random_device{}() }; public: RandomPlayer(std::string name, T symbol) : Player(name,
	symbol, PlayerType::RANDOM) {
} std::optional > choose_move() override {
	const Board* board
		= this->get_board_ptr(); if (!board) return std::nullopt; std::vector > moves = board
> get_valid_moves(this->symbol); if (moves.empty()) return std::nullopt;
std::uniform_int_distribution dist(0, static_cast(moves.size()) - 1); return moves[dist(rng)];
}
}; /**
* @brief Abstract UI interface (keeps Console I/O separate from game rules so GUIs are easy).
*/ template class UI {
public: virtual ~UI() = default; virtual void display_message(const
	std::string& message) = 0; virtual void display_board_matrix(const std::vector > & matrix) const =
	0; virtual std::array > , 2 > setup_players() = 0; virtual std::optional > get_human_move(const
		Player& player) = 0;
}; /** * @brief Standard Console (Terminal) UI base class. */ template class
ConsoleUI : public UI {
protected: int cell_width; std::string prompt_player_name(const
	std::string& label) {
	std::string name; std::cout << "Enter " << label << " name: ";
	std::getline(std::cin >> std::ws, name); return name;
} PlayerType prompt_player_type(const
	std::string& label) {
	std::cout << "Choose " << label << " type:\n" << "1. Human\n" << "2.
		Random Computer\n" << "3. Smart AI\n > "; int choice = 1; while (!(std::cin >> choice) || choice <
		1 || choice > 3) { std::cin.clear(); std::cin.ignore(std::numeric_limits::max(), '\n'); std::cout <<
		"Invalid choice. Enter 1, 2, or 3: "; } if (choice == 2) return PlayerType::RANDOM; if (choice == 3)
		return PlayerType::AI; return PlayerType::HUMAN;
} public: ConsoleUI(int width = 3) :
	cell_width(width) {
} void display_message(const std::string& message) override {
	std::cout <<
		message << "\n";
} void display_board_matrix(const std::vector > & matrix) const override {
	if
		(matrix.empty() || matrix[0].empty()) return; int rows = static_cast(matrix.size()); int cols =
		static_cast(matrix[0].size()); std::cout << "\n "; for (int j = 0; j < cols; ++j) std::cout <<
		std::setw(cell_width + 1) << j; std::cout << "\n " << std::string((cell_width + 2) * cols, '-') << "\n";
	for (int i = 0; i < rows; ++i) {
		std::cout << std::setw(2) << i << " |"; for (int j = 0; j < cols; ++j)
			std::cout << std::setw(cell_width) << matrix[i][j] << " |"; std::cout << "\n " << std::string((cell_width
				+ 2) * cols, '-') << "\n";
	} std::cout << std::endl;
}
}; /** * @brief Controls turn-taking and win/draw
checking. * Supports both Console loops (run) and GUI button clicks (submit_move + step_ai).
*/ template class GameEngine {
private: std::shared_ptr > boardPtr; std::array > , 2 > players;
	   std::shared_ptr > ui; int current_turn = 0; GameStatus status = GameStatus::IN_PROGRESS;
std::string status_message; public: GameEngine(std::shared_ptr > b, std::array > , 2 > p,
	std::shared_ptr > u = nullptr) : boardPtr(b), players(p), ui(u) {
	players[0]
> set_board_ptr(boardPtr.get()); players[1]->set_board_ptr(boardPtr.get());
} const Board&
get_board() const { return *boardPtr; } const Player& get_current_player() const {
	return
		*players[current_turn];
} GameStatus get_status() const { return status; } std::string
get_status_message() const { return status_message; } // Used by both GUI click handlers and
Console loop bool submit_move(const Move& move) {
	if (status !=
		GameStatus::IN_PROGRESS) return false; if (!boardPtr->update_board(move)) return false;
	Player& active = *players[current_turn]; Player& opponent = *players[1 - current_turn]; if
		(boardPtr->is_win(active)) {
		status = GameStatus::WIN; status_message = active.get_name() +
			" wins!";
	}
	else if (boardPtr->is_lose(active)) {
		status = GameStatus::LOSE; status_message =
			opponent.get_name() + " wins!";
	}
	else if (boardPtr->is_draw(active)) {
		status =
			GameStatus::DRAW; status_message = "Draw!";
	}
	else { current_turn = 1 - current_turn; } return
		true;
} // Lets AI or Random player take its turn automatically (useful in GUI after a human clicks)
bool step_ai() {
	if (status != GameStatus::IN_PROGRESS) return false; if (players[current_turn]
> get_type() == PlayerType::HUMAN) return false; std::optional > move = players[current_turn]
> choose_move(); if (!move) return false; return submit_move(*move);
} // Standard blocking loop
for Console games void run() {
	ui->display_board_matrix(boardPtr->get_display_matrix()); while
		(status == GameStatus::IN_PROGRESS) {
		Player& active = *players[current_turn]; auto
			fetch_move = [&]()->std::optional > { return (active.get_type() == PlayerType::HUMAN) ? ui
> get_human_move(active) : active.choose_move(); }; std::optional > move = fetch_move(); while
(!move || !submit_move(*move)) {
			ui->display_message("Invalid move. Try again."); move =
				fetch_move();
		} ui->display_board_matrix(boardPtr->get_display_matrix());
	} ui
> display_message(status_message);
}
}; } // namespace bgf