// Streamable требует вывода обоих полей в ostream. У std::vector<int>
// отсутствует operator<<, поэтому Pair<std::vector<int>, int> не компилируется.
// Для operator== требуется equality_comparable у обоих полей.
// Swapped копирует поля в новую пару в обратном порядке.

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <class T>
concept Streamable = requires(std::ostream& out, const T& value) {
  { out << value } -> std::same_as<std::ostream&>;
};

template <Streamable First, Streamable Second>
struct Pair {
  First first;
  Second second;

  template <class FirstValue, class SecondValue>
    requires std::constructible_from<First, FirstValue> &&
             std::constructible_from<Second, SecondValue>
  Pair(FirstValue&& first_value, SecondValue&& second_value)
      : first(std::forward<FirstValue>(first_value)),
        second(std::forward<SecondValue>(second_value)) {}

  bool operator==(const Pair& other) const
    requires std::equality_comparable<First> && std::equality_comparable<Second>
  {
    return first == other.first && second == other.second;
  }

  friend std::ostream& operator<<(std::ostream& out, const Pair& pair) {
    return out << '(' << pair.first << ", " << pair.second << ')';
  }

  Pair<Second, First> Swapped() const
    requires std::constructible_from<First, const First&> &&
             std::constructible_from<Second, const Second&>
  {
    return {second, first};
  }
};

template <Streamable First, Streamable Second>
Pair(First, Second) -> Pair<First, Second>;

using Rooms = std::vector<Pair<std::string, int>>;
using Courses = std::vector<Pair<int, std::string>>;

bool AtEnd(std::istream& input) {
  return (input >> std::ws).eof();
}

template <class T>
bool ReadNumber(std::istream& input, T& value) {
  std::string word;
  if (!(input >> word)) return false;
  std::istringstream number(word);
  return (number >> value) && number.eof();
}

template <class Entry>
bool RunJournal(const std::string& command, std::istream& input,
                const std::vector<Entry>& entries) {
  if (command == "print") {
    if (!AtEnd(input)) return false;
    for (std::size_t i = 0; i < entries.size(); ++i) {
      if (i != 0) std::cout << ' ';
      std::cout << entries[i];
    }
    std::cout << '\n';
    return true;
  }
  if (command != "eq") return false;
  std::ptrdiff_t left, right;
  if (!ReadNumber(input, left) || !ReadNumber(input, right) || !AtEnd(input) ||
      left < 0 || right < 0) {
    return false;
  }
  auto i = static_cast<std::size_t>(left);
  auto j = static_cast<std::size_t>(right);
  if (i >= entries.size() || j >= entries.size()) return false;
  std::cout << (entries[i] == entries[j] ? "equal" : "not equal") << '\n';
  return true;
}

bool RunRoom(const std::string& command, std::istream& input, Rooms& rooms) {
  if (command == "put") {
    std::string name;
    int room;
    if (!(input >> name) || !ReadNumber(input, room) || !AtEnd(input)) {
      return false;
    }
    rooms.emplace_back(std::move(name), room);
    return true;
  }
  if (command == "find") {
    std::string name;
    if (!(input >> name) || !AtEnd(input)) return false;
    auto it = std::find_if(rooms.begin(), rooms.end(),
                           [&name](const auto& pair) { return pair.first == name; });
    if (it == rooms.end()) return false;
    std::cout << *it << '\n';
    return true;
  }
  return RunJournal(command, input, rooms);
}

bool RunCourse(const std::string& command, std::istream& input, Courses& courses) {
  if (command == "put") {
    int slot;
    std::string title;
    if (!ReadNumber(input, slot) || !std::getline(input >> std::ws, title)) {
      return false;
    }
    title.erase(title.find_last_not_of(" \t\r\n\f\v") + 1);
    courses.emplace_back(slot, std::move(title));
    return true;
  }
  return RunJournal(command, input, courses);
}

int main() {
  Rooms rooms;
  Courses courses;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    std::string command, journal;
    if (!(input >> command)) continue;
    if (command == "quit" && AtEnd(input)) break;
    if (input >> journal) {
      if (journal == "room" && RunRoom(command, input, rooms)) continue;
      if (journal == "course" && RunCourse(command, input, courses)) continue;
    }
    std::cout << "error\n";
  }
  return 0;
}
