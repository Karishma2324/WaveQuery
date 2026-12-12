#include "vcd.hpp"

#include <algorithm>
#include <cstdlib>
#include <istream>
#include <sstream>
#include <unordered_map>

namespace wf {
namespace {

std::vector<std::string> split(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string word;
    while (iss >> word) tokens.push_back(word);
    return tokens;
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

}  // namespace

bool Database::load(std::istream& in, std::string& error) {
    signals_.clear();
    endTime_ = 0;

    std::unordered_map<std::string, std::vector<size_t>> byId;  // id code -> signal indices
    std::vector<std::string> scopes;
    bool inBody = false, skipping = false;
    uint64_t now = 0;
    std::string line;
    size_t lineNo = 0;

    // Record a value change for every signal that uses this id code.
    auto record = [&](const std::string& id, uint64_t value, bool unk) {
        auto it = byId.find(id);
        if (it == byId.end()) return;
        for (size_t idx : it->second) {
            Signal& s = signals_[idx];
            if (!s.times.empty()) {
                if (s.times.back() == now) {  // later write at same time wins
                    s.values.back() = value;
                    s.unknown.back() = unk ? 1 : 0;
                    continue;
                }
                if (s.values.back() == value && s.unknown.back() == (unk ? 1 : 0))
                    continue;  // not a real transition
            }
            s.times.push_back(now);
            s.values.push_back(value);
            s.unknown.push_back(unk ? 1 : 0);
        }
    };

    while (std::getline(in, line)) {
        ++lineNo;
        if (!inBody) {
            // ---- header section: scopes and variable declarations ----
            auto tok = split(line);
            if (tok.empty()) continue;
            if (skipping) {
                if (line.find("$end") != std::string::npos) skipping = false;
                continue;
            }
            const std::string& key = tok[0];
            if (key == "$scope") {
                if (tok.size() >= 3) scopes.push_back(tok[2]);
            } else if (key == "$upscope") {
                if (!scopes.empty()) scopes.pop_back();
            } else if (key == "$var") {
                if (tok.size() < 6) {
                    error = "line " + std::to_string(lineNo) + ": malformed $var";
                    return false;
                }
                Signal s;
                s.width = std::atoi(tok[2].c_str());
                for (const auto& sc : scopes) s.name += sc + ".";
                s.name += tok[4];
                byId[tok[3]].push_back(signals_.size());
                signals_.push_back(std::move(s));
            } else if (key == "$enddefinitions") {
                inBody = true;
            } else if (key[0] == '$') {
                if (line.find("$end") == std::string::npos) skipping = true;
            }
            continue;
        }

        // ---- body section: timestamps and value changes ----
        std::string s = trim(line);
        if (s.empty()) continue;
        char c = s[0];
        if (c == '#') {
            now = std::strtoull(s.c_str() + 1, nullptr, 10);
            endTime_ = std::max(endTime_, now);
        } else if (c == '$' || c == 'r' || c == 'R') {
            continue;  // $dumpvars, $end, real values are ignored
        } else if (c == 'b' || c == 'B') {
            size_t sp = s.find(' ');
            if (sp == std::string::npos) {
                error = "line " + std::to_string(lineNo) + ": malformed vector change";
                return false;
            }
            uint64_t v = 0;
            bool unk = false;
            for (size_t i = 1; i < sp; ++i) {
                char b = s[i];
                v = (v << 1) | (b == '1' ? 1u : 0u);
                if (b != '0' && b != '1') unk = true;
            }
            record(trim(s.substr(sp + 1)), v, unk);
        } else if (c == '0' || c == '1' || c == 'x' || c == 'X' || c == 'z' || c == 'Z') {
            bool unk = (c != '0' && c != '1');
            record(s.substr(1), c == '1', unk);
        }
    }

    if (signals_.empty()) {
        error = "no signals found (is this a VCD file?)";
        return false;
    }
    return true;
}

const Signal* Database::find(const std::string& name) const {
    for (const auto& s : signals_)
        if (s.name == name) return &s;
    for (const auto& s : signals_) {
        size_t p = s.name.rfind('.');
        std::string leaf = (p == std::string::npos) ? s.name : s.name.substr(p + 1);
        if (leaf == name) return &s;
    }
    return nullptr;
}

size_t Database::totalChanges() const {
    size_t n = 0;
    for (const auto& s : signals_) n += s.times.size();
    return n;
}

}  // namespace wf
