#include "query.hpp"

#include <algorithm>
#include <atomic>
#include <limits>
#include <thread>

namespace wf {

bool valueAt(const Signal& s, uint64_t t, uint64_t& value, bool& unknown) {
    auto it = std::upper_bound(s.times.begin(), s.times.end(), t);
    if (it == s.times.begin()) return false;  // no value yet at time t
    size_t idx = static_cast<size_t>(it - s.times.begin()) - 1;
    value = s.values[idx];
    unknown = s.unknown[idx] != 0;
    return true;
}

std::pair<size_t, size_t> changesInRange(const Signal& s, uint64_t t0, uint64_t t1) {
    auto first = std::lower_bound(s.times.begin(), s.times.end(), t0);
    auto last = std::upper_bound(s.times.begin(), s.times.end(), t1);
    if (last < first) last = first;
    return {static_cast<size_t>(first - s.times.begin()),
            static_cast<size_t>(last - s.times.begin())};
}

uint64_t countRisingEdges(const Signal& s) {
    if (s.width != 1) return 0;
    uint64_t n = 0;
    for (size_t i = 1; i < s.times.size(); ++i)
        if (!s.unknown[i] && !s.unknown[i - 1] && s.values[i - 1] == 0 && s.values[i] == 1) ++n;
    return n;
}

std::vector<Interval> whenBoth(const Signal& a, uint64_t va, const Signal& b, uint64_t vb,
                               uint64_t endTime) {
    std::vector<Interval> out;
    const uint64_t kNever = std::numeric_limits<uint64_t>::max();
    size_t i = 0, j = 0;
    bool hasA = false, hasB = false, unkA = false, unkB = false, active = false;
    uint64_t curA = 0, curB = 0, start = 0;

    while (i < a.times.size() || j < b.times.size()) {
        uint64_t ta = i < a.times.size() ? a.times[i] : kNever;
        uint64_t tb = j < b.times.size() ? b.times[j] : kNever;
        uint64_t t = std::min(ta, tb);
        while (i < a.times.size() && a.times[i] == t) {
            curA = a.values[i]; unkA = a.unknown[i] != 0; hasA = true; ++i;
        }
        while (j < b.times.size() && b.times[j] == t) {
            curB = b.values[j]; unkB = b.unknown[j] != 0; hasB = true; ++j;
        }
        bool match = hasA && hasB && !unkA && !unkB && curA == va && curB == vb;
        if (match && !active) {
            active = true;
            start = t;
        } else if (!match && active) {
            active = false;
            out.push_back({start, t});
        }
    }
    if (active) out.push_back({start, endTime});
    return out;
}

std::vector<uint64_t> countRisingEdgesAll(const Database& db, unsigned threads) {
    const auto& sigs = db.signals();
    std::vector<uint64_t> result(sigs.size(), 0);
    if (threads <= 1 || sigs.size() < 2) {
        for (size_t i = 0; i < sigs.size(); ++i) result[i] = countRisingEdges(sigs[i]);
        return result;
    }
    // Workers pull the next signal index from a shared atomic counter (dynamic scheduling),
    // so threads stay busy even when signals have very different numbers of changes.
    std::atomic<size_t> next{0};
    auto worker = [&]() {
        for (size_t i = next.fetch_add(1); i < sigs.size(); i = next.fetch_add(1))
            result[i] = countRisingEdges(sigs[i]);  // each thread writes a distinct slot
    };
    std::vector<std::thread> pool;
    for (unsigned k = 0; k < threads; ++k) pool.emplace_back(worker);
    for (auto& th : pool) th.join();
    return result;
}

}  // namespace wf
