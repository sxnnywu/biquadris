module blocksequence;

import <fstream>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;
import types;

// parse block types
namespace {
BlockType parseBlockType(char symbol, const std::string &filename) {
  switch (symbol) {
    case 'I':
      return BlockType::I;
    case 'J':
      return BlockType::J;
    case 'L':
      return BlockType::L;
    case 'O':
      return BlockType::O;
    case 'S':
      return BlockType::S;
    case 'Z':
      return BlockType::Z;
    case 'T':
      return BlockType::T;
    default:
      throw std::runtime_error{
          std::string{"Invalid block type in sequence: "} + symbol + " (" + filename + ")"};
  }
}
}

// load
void BlockSequence::load(const std::string &filename) {

  // open file for reading
  std::ifstream file{filename};

  // no file opened
  if (!file) {
    throw std::runtime_error{"Could not open block sequence: " + filename};
  }

  // initialize list of blocktypes (block sequence)
  std::vector<BlockType> loadedBlocks;

  // read each char in file into symbol, parse, add to loadedBlocks
  char symbol;
  while (file >> symbol) {
    loadedBlocks.push_back(parseBlockType(symbol, filename));
  }

  // file read error
  if (file.bad()) {
    throw std::runtime_error{"Could not read block sequence: " + filename};
  }

  // block sequence is empty
  if (loadedBlocks.empty()) {
    throw std::runtime_error{"Block sequence is empty: " + filename};
  }

  // keep previous sequence if reading/validating new file fails
  blocks = std::move(loadedBlocks);
  nextIndex = 0;
}

// increment bookmark
BlockType BlockSequence::next() {

  // store current block type then advance bookmark
  const BlockType type = blocks.at(nextIndex);
  ++nextIndex;

  // reached the end -> bookmark goes back to 0
  if (nextIndex == blocks.size()) {
    nextIndex = 0;
  }

  return type;
}
