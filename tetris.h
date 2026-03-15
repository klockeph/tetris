#include <stdint.h>
#include <vector>

using Shape = std::vector<std::vector<bool>>;

constexpr size_t HEIGHT = 20;
constexpr size_t WIDTH = 10;

struct PositionedBlock {
  Shape s;
  size_t pos_x;
  size_t pos_y;

  PositionedBlock(Shape s_);
  PositionedBlock(Shape s_, size_t pos_x, size_t pos_y);

  static PositionedBlock MakeRandom();

  std::vector<std::pair<size_t, size_t>> GlobalCoordinates();
};

class GameState {

public:
  GameState();

  bool IsGameOver();

  void Print();

  // Called by User OR GameTick
  void MoveDown();

  void MoveLeft();

  void MoveRight();

  void RotateLeft();

  void RotateRight();

private:
  bool FieldAt(size_t x, size_t y);
  void FieldSet(size_t x, size_t y);
  bool TryCompactRow(size_t y);

  // Returns true if the new position/shape fits on the board.
  bool BlockFits(const Shape &s, size_t x, size_t y);

  PositionedBlock current_block;
  uint64_t score = 0;
  std::array<bool, HEIGHT * WIDTH> field = {};
};
