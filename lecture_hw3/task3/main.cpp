// В копирующем присваивании создаю копию и обмениваю её буфер со своим.
// В перемещающем присваивании создаю временный объект через move и делаю Swap.
// При move a a первый обмен забирает буфер, второй возвращает его в a.

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

constexpr auto kMaxDraftSize =
    static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max());

class Draft {
 public:
  Draft() = default;
  ~Draft() { delete[] data_; }

  Draft(const Draft& other)
      : data_(other.size_ == 0 ? nullptr : new char[other.size_]),
        size_(other.size_),
        capacity_(other.size_) {
    if (size_ != 0) std::memcpy(data_, other.data_, size_);
  }

  Draft(Draft&& other) noexcept { Swap(other); }

  Draft& operator=(const Draft& other) {
    Draft copy(other);
    Swap(copy);
    return *this;
  }

  Draft& operator=(Draft&& other) noexcept {
    Draft moved(std::move(other));
    Swap(moved);
    return *this;
  }

  void append(const std::string& text) {
    if (text.empty()) return;
    if (text.size() > kMaxDraftSize - size_) {
      throw std::length_error("draft is too long");
    }
    std::size_t new_size = size_ + text.size();
    if (new_size > capacity_) {
      std::size_t new_capacity = new_size;
      if (capacity_ <= kMaxDraftSize / 2) {
        new_capacity = std::max(new_capacity, 2 * capacity_);
      }
      char* new_data = new char[new_capacity];
      if (size_ != 0) std::memcpy(new_data, data_, size_);
      delete[] data_;
      data_ = new_data;
      capacity_ = new_capacity;
    }
    std::memcpy(data_ + size_, text.data(), text.size());
    size_ = new_size;
  }

  void clear() noexcept { size_ = 0; }

  friend std::ostream& operator<<(std::ostream& out, const Draft& draft) {
    if (draft.size_ == 0) return out << "(empty)";
    return out.write(draft.data_, static_cast<std::streamsize>(draft.size_));
  }

 private:
  void Swap(Draft& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
  }

  char* data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};

using Drafts = std::unordered_map<std::string, Draft>;

bool AtEnd(std::istream& input) {
  return (input >> std::ws).eof();
}

bool Run(const std::string& command, std::istream& input, Drafts& drafts) {
  std::string name;
  if (!(input >> name)) return false;
  if (command == "new") {
    if (!AtEnd(input)) return false;
    drafts[name].clear();
    return true;
  }
  auto it = drafts.find(name);
  if (it == drafts.end()) return false;
  Draft& draft = it->second;
  if (command == "show") {
    if (!AtEnd(input)) return false;
    std::cout << draft << '\n';
    return true;
  }

  std::string argument;
  if (!(input >> argument) || !AtEnd(input)) return false;
  if (command == "append") {
    draft.append(argument);
    return true;
  }
  if (command != "copy" && command != "move") return false;
  auto source = drafts.find(argument);
  if (source == drafts.end()) return false;
  if (command == "copy") {
    draft = source->second;
  } else {
    draft = std::move(source->second);
  }
  return true;
}

int main() {
  Drafts drafts;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command)) continue;
    if (command == "quit" && AtEnd(input)) break;
    if (!Run(command, input, drafts)) std::cout << "error\n";
  }
  return 0;
}
