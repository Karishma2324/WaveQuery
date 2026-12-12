#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace wf {

// One signal's value history, stored as parallel arrays sorted by time.
struct Signal {
    std::string name;              // full hierarchical name, e.g. top.cpu.clk
    int width = 1;
    std::vector<uint64_t> times;   // change times (non-decreasing)
    std::vector<uint64_t> values;  // value after each change (low 64 bits)
    std::vector<uint8_t> unknown;  // 1 if the value contains x or z
};

// In-memory waveform database loaded from a (subset of a) VCD file.
class Database {
public:
    bool load(std::istream& in, std::string& error);
    const Signal* find(const std::string& name) const;  // full or leaf name
    const std::vector<Signal>& signals() const { return signals_; }
    uint64_t endTime() const { return endTime_; }
    size_t totalChanges() const;

private:
    std::vector<Signal> signals_;
    uint64_t endTime_ = 0;
};

}  // namespace wf
