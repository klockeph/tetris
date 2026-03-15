#include "tetris.h"

#include <cassert>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

enum BlockType {
  STRAIGHT = 0,
  SQUARE = 1,
  RANGLE = 2,
  LANGLE = 3,
  LZIGZAG = 4,
  RZIGZAG = 5,
  BLOCK_COUNT,
};

BlockType GetRandomBlockType() {
  return static_cast<BlockType>(std::rand() % BLOCK_COUNT);
}

template <BlockType> Shape GetShape();

template <> Shape GetShape<STRAIGHT>() {
  return {{true}, {true}, {true}, {true}};
}
template <> Shape GetShape<SQUARE>() { return {{true, true}, {true, true}}; }
template <> Shape GetShape<RANGLE>() {
  return {{true, true}, {true, false}, {true, false}};
}
template <> Shape GetShape<LANGLE>() {
  return {{true, true}, {false, true}, {false, true}};
}
template <> Shape GetShape<LZIGZAG>() {
  return {{true, true, false}, {false, true, true}};
}
template <> Shape GetShape<RZIGZAG>() {
  return {{false, true, true}, {true, true, false}};
}

static const Shape ALL_SHAPES[] = {GetShape<STRAIGHT>(), GetShape<SQUARE>(),
                                   GetShape<RANGLE>(),   GetShape<LANGLE>(),
                                   GetShape<LZIGZAG>(),  GetShape<RZIGZAG>()};

Shape GetShape(BlockType t) { return ALL_SHAPES[static_cast<size_t>(t)]; }

// Actually not used...
// We could generate RANGLE from Transpose(LANGLE) but no need..

Shape GetEmptyTransposed(const Shape &input) {
  Shape output;
  std::vector<bool> out_line;
  out_line.resize(input.size(), false);
  output.resize(input[0].size(), out_line);
  return output;
}

Shape TransposeShape(const Shape &input) {
  Shape output = GetEmptyTransposed(input);

  for (int i = 0; i < input.size(); ++i) {
    for (int j = 0; j < input[i].size(); ++j) {
      output[j][i] = input[i][j];
    }
  }

  return output;
}

Shape RotateShapeRight(const Shape &input) {
  Shape output = GetEmptyTransposed(input);
  for (int i = 0; i < output.size(); ++i) {
    for (int j = 0; j < output[i].size(); ++j) {
      output[i][j] = input[input.size() - j - 1][i];
    }
  }
  return output;
}

Shape RotateShapeLeft(const Shape &input) {
  Shape output = GetEmptyTransposed(input);
  for (int i = 0; i < output.size(); ++i) {
    for (int j = 0; j < output[i].size(); ++j) {
      output[i][j] = input[j][output.size() - i - 1];
    }
  }
  return output;
}

char RenderBool(const bool b) {
  if (b) {
    return '#';
  } else {
    return ' ';
  }
}

void DebugPrint(const Shape &s) {
  for (int i = 0; i < s.size(); ++i) {
    for (int j = 0; j < s[i].size(); ++j) {
      std::cout << RenderBool(s[i][j]);
    }
    std::cout << "\n";
  }
}

PositionedBlock::PositionedBlock(Shape s_)
    : s(std::move(s_)), pos_x((WIDTH - s[0].size()) / 2), pos_y(0) {}

PositionedBlock::PositionedBlock(Shape s_, size_t x, size_t y)
    : s(std::move(s_)), pos_x(x), pos_y(y) {}

PositionedBlock PositionedBlock::MakeRandom() {
  return PositionedBlock{GetShape(GetRandomBlockType())};
}

std::vector<std::pair<size_t, size_t>> PositionedBlock::GlobalCoordinates() {
  std::vector<std::pair<size_t, size_t>> out;
  for (int i = 0; i < s.size(); ++i) {
    for (int j = 0; j < s[i].size(); ++j) {
      if (s[i][j]) {
        out.emplace_back(j + pos_x, i + pos_y);
      }
    }
  }
  return out;
}

GameState::GameState() : current_block(PositionedBlock::MakeRandom()) {}

void GameState::Print() {
  std::vector<std::string> output_buf;
  std::string output_line(WIDTH, ' ');
  output_buf.resize(HEIGHT, output_line);

  for (int i = 0; i < HEIGHT; ++i) {
    for (int j = 0; j < WIDTH; ++j) {
      output_buf[i][j] = RenderBool(FieldAt(j, i));
    }
  }

  // TODO: Clear screen!

  for (auto [x, y] : current_block.GlobalCoordinates()) {
    output_buf[y][x] = RenderBool(true);
  }

  std::cout << "\nTetris! Score = " << score << '\n';
  const std::string topline(WIDTH + 2, '=');
  std::cout << topline << "\n";
  for (int i = 0; i < HEIGHT; ++i) {
    std::cout << "|" << output_buf[i] << "|" << std::endl;
  }

  std::cout << topline << "\n";
}

// Called by User OR GameTick
void GameState::MoveDown() {
  if (BlockFits(current_block.s, current_block.pos_x,
                current_block.pos_y + 1)) {
    current_block.pos_y += 1;
  } else {
    // We hit the bottom! Place the block, do all the necessary computations,
    // then get a new block.
    for (auto [x, y] : current_block.GlobalCoordinates()) {
      FieldSet(x, y);
    }

    // Check if the game is over (because then current_block.pos_y would be 0..)
    if (current_block.pos_y == 0) {
      return;
    }

    for (int i = current_block.pos_y + current_block.s.size() - 1;
         i >= current_block.pos_y; --i) {
      if (TryCompactRow(i)) {
        score += 100;
      }
    }

    current_block = PositionedBlock::MakeRandom();
  }
}

// Called by User
void GameState::MoveLeft() {
  if (BlockFits(current_block.s, current_block.pos_x - 1,
                current_block.pos_y)) {
    current_block.pos_x -= 1;
  }
}

// Called by User
void GameState::MoveRight() {
  if (BlockFits(current_block.s, current_block.pos_x + 1,
                current_block.pos_y)) {
    current_block.pos_x += 1;
  }
}

// Called by User
void GameState::RotateLeft() {
  auto new_s = RotateShapeLeft(current_block.s);
  if (BlockFits(new_s, current_block.pos_x, current_block.pos_y)) {
    auto new_s = RotateShapeLeft(current_block.s);
    current_block.s = std::move(new_s);
  }
}

// Called by User
void GameState::RotateRight() {
  auto new_s = RotateShapeRight(current_block.s);
  if (BlockFits(new_s, current_block.pos_x, current_block.pos_y)) {
    current_block.s = std::move(new_s);
  }
}

bool GameState::FieldAt(size_t x, size_t y) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
    return true;
  }
  return field[y * WIDTH + x];
}

void GameState::FieldSet(size_t x, size_t y) {
  assert(x < WIDTH);
  assert(y < HEIGHT);
  field[y * WIDTH + x] = true;
}

bool GameState::TryCompactRow(size_t y) {
  for (int x = 0; x < WIDTH; ++x) {
    if (!FieldAt(x, y)) {
      return false;
    }
  }
  // Row Y is all zeroes. Need to clear it / move the rest of the board down!
  size_t remaining_size = y * WIDTH;
  std::memmove(field.data() + WIDTH, field.data(), remaining_size);
  std::memset(field.data(), false, WIDTH);
  return true;
}

// Returns true if the new position/shape fits on the board.
bool GameState::BlockFits(const Shape &s, size_t x, size_t y) {
  // We scan the block and the board and check for collisions.
  // In a sense we could also have represented the shape as a bitmask that we
  // can overlay on the board..
  PositionedBlock p{s, x, y};
  for (auto [xg, yg] : p.GlobalCoordinates()) {
    if (FieldAt(xg, yg)) {
      return false;
    }
  }

  return true;
}

bool GameState::IsGameOver() {
  for (int x = 0; x < WIDTH; ++x) {
    if (FieldAt(x, 0)) {
      return true;
    }
  }
  return false;
}

void selftest() {
  for (size_t i = 0; i < BLOCK_COUNT; ++i) {
    std::cout << "Shape " << i << ":\n";
    BlockType type = static_cast<BlockType>(i);
    auto shape = GetShape(type);
    DebugPrint(shape);
    std::cout << "\nRight:\n";
    DebugPrint(RotateShapeRight(shape));
    std::cout << "\nLeft:\n";
    DebugPrint(RotateShapeLeft(shape));
    std::cout << "\n\n";
  }

  std::cout << "SELFTEST COMPLETE. Press ENTER to start\n";
  std::string l;
  std::getline(std::cin, l);
}

int main(int argc, char *argv[]) {
  // selftest();

  std::srand(std::time({}));

  GameState state;

  while (!state.IsGameOver()) {
    state.Print();

    // TODO: Handle input!
    switch (std::rand() % 8) {
    case 0:
    case 1:
    case 2:
      state.MoveLeft();
      break;
    case 3:
    case 4:
    case 5:
      state.MoveRight();
      break;
    case 6:
      state.RotateLeft();
      break;
    case 7:
      state.RotateRight();
      break;
    }

    state.Print();

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    state.MoveDown();
  }
}
