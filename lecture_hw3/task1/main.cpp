// best печатает первую запись с максимальным баллом в формате id:score.
// При пустом журнале best выбрасывает StateError.
// Пример ввода
// add 1 7
// add 2 9
// add 3 9
// best
// stop

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr int kMinScore = 0;
constexpr int kMaxScore = 10;

struct LabError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct ParseError : LabError {
  using LabError::LabError;
};

struct RangeError : LabError {
  using LabError::LabError;
};

struct StateError : LabError {
  using LabError::LabError;
};

struct Record {
  int id;
  int score;
};

using Journal = std::vector<Record>;
using Words = std::vector<std::string>;

std::ostream& operator<<(std::ostream& out, const Record& record) {
  return out << record.id << ':' << record.score;
}

void Add(Journal& journal, int id, long long score) {
  if (score < kMinScore || score > kMaxScore) {
    throw RangeError("score out of range");
  }
  journal.push_back({id, static_cast<int>(score)});
}

void Undo(Journal& journal) {
  if (journal.empty()) throw StateError("nothing to undo");
  journal.pop_back();
}

void List(const Journal& journal) {
  if (journal.empty()) {
    std::cout << "(empty)\n";
    return;
  }
  for (std::size_t i = 0; i < journal.size(); ++i) {
    if (i != 0) std::cout << ' ';
    std::cout << journal[i];
  }
  std::cout << '\n';
}

void Best(const Journal& journal) {
  if (journal.empty()) throw StateError("journal is empty");
  auto best = std::max_element(
      journal.begin(), journal.end(),
      [](const Record& left, const Record& right) { return left.score < right.score; });
  std::cout << *best << '\n';
}

template <class T>
T Number(const std::string& word) {
  std::istringstream input(word);
  T value;
  if (!(input >> value) || !input.eof()) throw ParseError("invalid number");
  return value;
}

bool Run(Journal& journal, const Words& words) {
  const auto& command = words.front();
  if (command == "add") {
    if (words.size() != 3) throw ParseError("expected id and score");
    Add(journal, Number<int>(words[1]), Number<long long>(words[2]));
    return true;
  }
  if (words.size() != 1) throw ParseError("unexpected arguments");
  if (command == "stop") return false;
  if (command == "undo") {
    Undo(journal);
  } else if (command == "list") {
    List(journal);
  } else if (command == "best") {
    Best(journal);
  } else {
    throw ParseError("unknown command");
  }
  return true;
}

int main() {
  Journal journal;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    Words words;
    for (std::string word; input >> word;) words.push_back(word);
    try {
      if (!words.empty() && !Run(journal, words)) break;
    } catch (const LabError& error) {
      std::cout << "error: " << error.what() << '\n';
    }
  }
  return 0;
}
