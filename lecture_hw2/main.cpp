#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct FleetError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct CommandError : FleetError {
  using FleetError::FleetError;
};

struct InspectionError : FleetError {
  InspectionError() : FleetError("inspection rejected") {}
};

struct InventoryItem {
  virtual ~InventoryItem() = default;
  virtual const std::string& Id() const = 0;
  virtual const std::string& Name() const = 0;
  virtual void Describe(std::ostream& out) const = 0;
  virtual void Inspect() const {}
  virtual bool ForNovice() const { return false; }
  virtual double DailyEnergy() const { return 0.0; }

  bool operator<(const InventoryItem& other) const { return Id() < other.Id(); }
  bool operator==(const InventoryItem& other) const { return Id() == other.Id(); }
};

std::ostream& operator<<(std::ostream& out, const InventoryItem& item) {
  item.Describe(out);
  return out;
}

class Item : public InventoryItem {
 public:
  Item(std::string id, std::string name)
      : id_(std::move(id)), name_(std::move(name)) {
    if (id_.empty() || name_.empty()) throw CommandError("expected id and name");
  }

  const std::string& Id() const override { return id_; }
  const std::string& Name() const override { return name_; }
  void Describe(std::ostream& out) const override { out << id_ << ' ' << name_; }

 private:
  std::string id_;
  std::string name_;
};

class Transport : public Item {
 public:
  Transport(const std::string& id, const std::string& name, int score)
      : Item(id, name), score_(score) {
    if (score < 1 || score > 10) throw CommandError("score must be 1..10");
  }

  bool ForNovice() const override { return score_ >= 6; }
  void Inspect() const override {
    std::string name = Name();
    for (char& c : name) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (name.find("broken") != std::string::npos) throw InspectionError();
  }

 private:
  int score_;
};

struct Bike : Transport {
  using Transport::Transport;
};

struct KickScooter : Transport {
  using Transport::Transport;
};

struct EnergyConsumer {
  virtual ~EnergyConsumer() = default;
  virtual double DailyEnergy() const = 0;
};

template <class T>
class Electric : public T, public EnergyConsumer {
 public:
  Electric(T item, double energy) : T(std::move(item)), energy_(energy) {
    if (!std::isfinite(energy) || energy < 0) throw CommandError("invalid energy");
  }

  double DailyEnergy() const override { return energy_; }

 private:
  double energy_;
};

using Words = std::vector<std::string>;

void CheckSize(const Words& words, std::size_t size) {
  if (words.size() != size) throw CommandError("wrong number of arguments");
}

template <class T>
T Number(const std::string& word) {
  std::istringstream input(word);
  T value;
  if (!(input >> value) || !input.eof()) throw CommandError("invalid number");
  return value;
}

std::unique_ptr<InventoryItem> MakeItem(const Words& words) {
  if (words.size() < 4) throw CommandError("expected type, id and name");
  const auto& type = words[1];
  const auto& id = words[2];
  const auto& name = words[3];
  if (type == "helmet") {
    CheckSize(words, 4);
    return std::make_unique<Item>(id, name);
  }
  if (type == "dock") {
    CheckSize(words, 5);
    return std::make_unique<Electric<Item>>(Item(id, name), Number<double>(words[4]));
  }
  if (type == "bike" || type == "kick") {
    CheckSize(words, 5);
    int score = Number<int>(words[4]);
    if (type == "bike") return std::make_unique<Bike>(id, name, score);
    return std::make_unique<KickScooter>(id, name, score);
  }
  if (type == "scooter" || type == "ebike") {
    CheckSize(words, 6);
    double energy = Number<double>(words[4]);
    int score = Number<int>(words[5]);
    if (type == "ebike") {
      return std::make_unique<Electric<Bike>>(Bike(id, name, score), energy);
    }
    return std::make_unique<Electric<KickScooter>>(KickScooter(id, name, score), energy);
  }
  throw CommandError("unknown item type");
}

class Fleet {
  std::vector<std::shared_ptr<InventoryItem>> items_;
  std::weak_ptr<InventoryItem> focus_;

  auto Find(const std::string& id) {
    auto it = std::find_if(items_.begin(), items_.end(),
                           [&id](const auto& item) { return item->Id() == id; });
    if (it == items_.end()) throw CommandError("unknown id");
    return it;
  }

 public:
  void Add(std::unique_ptr<InventoryItem> item) {
    item->Inspect();
    auto pos = std::lower_bound(items_.begin(), items_.end(), item,
        [](const auto& left, const auto& right) { return *left < *right; });
    if (pos != items_.end() && **pos == *item) throw CommandError("duplicate id");
    items_.insert(pos, std::shared_ptr<InventoryItem>(std::move(item)));
  }

  void Remove(const std::string& id) { items_.erase(Find(id)); }
  void Focus(const std::string& id) { focus_ = *Find(id); }

  void ShowFocus() const {
    if (auto item = focus_.lock()) {
      std::cout << *item << '\n';
    } else {
      std::cout << "removed\n";
    }
  }

  void List(bool novices_only) const {
    for (const auto& item : items_) {
      if (!novices_only || item->ForNovice()) std::cout << *item << '\n';
    }
  }

  std::size_t Size() const { return items_.size(); }
  std::size_t CountNovice() const {
    return std::count_if(items_.begin(), items_.end(),
                         [](const auto& item) { return item->ForNovice(); });
  }

  double Energy() const {
    double total = 0.0;
    for (const auto& item : items_) total += item->DailyEnergy();
    return total;
  }
};

bool Run(Fleet& fleet, const Words& words) {
  const auto& cmd = words.front();
  if (cmd == "add") {
    fleet.Add(MakeItem(words));
    return true;
  }
  bool takes_id = cmd == "focus" || cmd == "remove";
  CheckSize(words, takes_id ? 2 : 1);
  if (cmd == "quit") return false;
  if (cmd == "focus") {
    fleet.Focus(words[1]);
  } else if (cmd == "remove") {
    fleet.Remove(words[1]);
  } else if (cmd == "list" || cmd == "novice") {
    fleet.List(cmd == "novice");
  } else if (cmd == "show_focus") {
    fleet.ShowFocus();
  } else if (cmd == "energy") {
    std::cout << fleet.Energy() << '\n';
  } else if (cmd == "report") {
    std::cout << fleet.Size() << ' ' << fleet.Energy() << '\n';
  } else if (cmd == "count_novice") {
    std::cout << fleet.CountNovice() << '\n';
  } else {
    throw CommandError("unknown command");
  }
  return true;
}

int main() {
  Fleet fleet;
  std::cout << std::fixed << std::setprecision(1);
  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream input(line);
    Words words;
    for (std::string word; input >> word;) words.push_back(word);
    try {
      if (!words.empty() && !Run(fleet, words)) break;
    } catch (const FleetError& error) {
      std::cout << "error: " << error.what() << '\n';
    }
  }
  return 0;
}
