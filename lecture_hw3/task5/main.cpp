// PrinterGuard занимает лабораторный принтер. Rename меняет его имя.
// При исключении released появляется перед error, после catch флаг даёт free.

#include <cstdio>
#include <stdexcept>
#include <string>
#include <utility>

class Printer {
 public:
  explicit Printer(std::string name) : name_(std::move(name)) {}

  Printer(const Printer&) = delete;
  Printer& operator=(const Printer&) = delete;

  bool IsBusy() const { return busy_; }

 private:
  friend class PrinterGuard;

  std::string name_;
  bool busy_ = false;
};

class PrinterGuard {
 public:
  explicit PrinterGuard(Printer& printer) : printer_(printer) {
    if (printer_.busy_) throw std::logic_error("printer is busy");
    printer_.busy_ = true;
    std::printf("acquired %s\n", printer_.name_.c_str());
  }

  ~PrinterGuard() {
    printer_.busy_ = false;
    std::printf("released %s\n", printer_.name_.c_str());
  }

  PrinterGuard(const PrinterGuard&) = delete;
  PrinterGuard& operator=(const PrinterGuard&) = delete;

  void use() const {
    if (printer_.busy_) std::printf("using %s\n", printer_.name_.c_str());
  }

  void Rename(std::string name) { printer_.name_ = std::move(name); }

 private:
  Printer& printer_;
};

void PrintState(const Printer& printer) {
  std::printf("%s\n", printer.IsBusy() ? "busy" : "free");
}

int main() {
  Printer printer("lab-printer");
  {
    PrinterGuard guard(printer);
    guard.use();
  }
  PrintState(printer);

  try {
    PrinterGuard guard(printer);
    throw std::runtime_error("simulated failure");
  } catch (const std::runtime_error& error) {
    std::printf("error: %s\n", error.what());
  }
  PrintState(printer);
  return 0;
}
