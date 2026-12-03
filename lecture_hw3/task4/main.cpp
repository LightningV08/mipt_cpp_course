// filter_priority k оставляет заявки с приоритетом не ниже k.

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Request {
  int id;
  int course;
  int priority;
};

struct IsCourse {
  int course;

  bool operator()(const Request& request) const { return request.course == course; }
};

void Filter(std::vector<Request>& requests,
            const std::function<bool(const Request&)>& keep) {
  std::erase_if(requests, [&keep](const Request& request) { return !keep(request); });
}

void Print(const std::vector<Request>& requests) {
  if (requests.empty()) {
    std::cout << "(empty)\n";
    return;
  }
  for (std::size_t i = 0; i < requests.size(); ++i) {
    if (i != 0) std::cout << ' ';
    const auto& request = requests[i];
    std::cout << request.id << ':' << request.course << ':' << request.priority;
  }
  std::cout << '\n';
}

bool AtEnd(std::istream& input) {
  return (input >> std::ws).eof();
}

bool ReadNumber(std::istream& input, int& value) {
  std::string word;
  if (!(input >> word)) return false;
  std::istringstream number(word);
  return (number >> value) && number.eof();
}

bool Run(const std::string& command, std::istream& input,
         std::vector<Request>& requests) {
  if (command == "add") {
    Request request;
    if (!ReadNumber(input, request.id) || !ReadNumber(input, request.course) ||
        !ReadNumber(input, request.priority) || !AtEnd(input)) {
      return false;
    }
    requests.push_back(request);
    return true;
  }
  if (command == "filter_course" || command == "filter_priority") {
    int value;
    if (!ReadNumber(input, value) || !AtEnd(input)) return false;
    if (command == "filter_course") {
      Filter(requests, IsCourse{value});
    } else {
      Filter(requests, [value](const Request& request) { return request.priority >= value; });
    }
    return true;
  }
  if (!AtEnd(input)) return false;
  if (command == "print") {
    Print(requests);
  } else if (command == "sort_priority") {
    std::stable_sort(requests.begin(), requests.end(),
                     [](const Request& left, const Request& right) {
                       return left.priority > right.priority;
                     });
  } else {
    return false;
  }
  return true;
}

int main() {
  std::vector<Request> requests;
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    std::string command;
    if (!(input >> command)) continue;
    if (command == "quit" && AtEnd(input)) break;
    if (!Run(command, input, requests)) std::cout << "error\n";
  }
  return 0;
}
