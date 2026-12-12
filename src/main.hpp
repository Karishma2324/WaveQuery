// wavequery: load a VCD waveform file and run debug-style queries on it.
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <thread>

#include "query.hpp"
#include "vcd.hpp"

using Clock = std::chrono::steady_clock;
static double msSince(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

static void usage() {
    std::cout <<
        "Usage: wavequery <file.vcd> <command> [args]\n"
        "Commands:\n"
        "  info                          file summary\n"
        "  list                          list signals\n"
        "  value <sig> <time>            value of a signal at a time\n"
        "  changes <sig> <t0> <t1>       value changes within [t0, t1]\n"
        "  edges <sig>                   rising-edge count of a 1-bit signal\n"
        "  when <sigA> <vA> <sigB> <vB>  intervals where sigA==vA AND sigB==vB\n"
        "  bench                         sequential vs parallel timing\n";
}

static const wf::Signal* need(const wf::Database& db, const std::string& name) {
    const wf::Signal* s = db.find(name);
    if (!s) std::cerr << "signal not found: " << name << "\n";
    return s;
}

int main(int argc, char** argv) {
    if (argc < 3) { usage(); return 1; }
    std::ifstream file(argv[1]);
    if (!file) { std::cerr << "cannot open " << argv[1] << "\n"; return 1; }

    wf::Database db;
    std::string err;
    auto t0 = Clock::now();
    if (!db.load(file, err)) { std::cerr << "parse error: " << err << "\n"; return 1; }
    double loadMs = msSince(t0);
    std::string cmd = argv[2];

    if (cmd == "info") {
        std::cout << "signals: " << db.signals().size() << "\nchanges: " << db.totalChanges()
                  << "\nend time: " << db.endTime() << "\nload time: " << loadMs << " ms\n";
    } else if (cmd == "list") {
        for (const auto& s : db.signals())
            std::cout << s.name << "  width=" << s.width << "  changes=" << s.times.size() << "\n";
    } else if (cmd == "value" && argc >= 5) {
        const wf::Signal* s = need(db, argv[3]);
        if (!s) return 1;
        uint64_t v; bool unk;
        if (!wf::valueAt(*s, std::strtoull(argv[4], nullptr, 10), v, unk))
            std::cout << "undefined (before first change)\n";
        else if (unk) std::cout << "x/z\n";
        else std::cout << v << "\n";
    } else if (cmd == "changes" && argc >= 6) {
        const wf::Signal* s = need(db, argv[3]);
        if (!s) return 1;
        auto r = wf::changesInRange(*s, std::strtoull(argv[4], nullptr, 10),
                                    std::strtoull(argv[5], nullptr, 10));
        std::cout << (r.second - r.first) << " changes\n";
        for (size_t i = r.first; i < r.second && i < r.first + 20; ++i)
            std::cout << "  t=" << s->times[i] << "  value=" << (s->unknown[i] ? "x" : std::to_string(s->values[i])) << "\n";
    } else if (cmd == "edges" && argc >= 4) {
        const wf::Signal* s = need(db, argv[3]);
        if (!s) return 1;
        std::cout << wf::countRisingEdges(*s) << " rising edges\n";
    } else if (cmd == "when" && argc >= 7) {
        const wf::Signal* a = need(db, argv[3]);
        const wf::Signal* b = need(db, argv[5]);
        if (!a || !b) return 1;
        auto iv = wf::whenBoth(*a, std::strtoull(argv[4], nullptr, 10), *b,
                               std::strtoull(argv[6], nullptr, 10), db.endTime());
        std::cout << iv.size() << " intervals\n";
        for (size_t i = 0; i < iv.size() && i < 20; ++i)
            std::cout << "  [" << iv[i].start << ", " << iv[i].end << ")\n";
    } else if (cmd == "bench") {
        unsigned hw = std::max(1u, std::thread::hardware_concurrency());
        auto a = Clock::now();
        auto seq = wf::countRisingEdgesAll(db, 1);
        double seqMs = msSince(a);
        a = Clock::now();
        auto par = wf::countRisingEdgesAll(db, hw);
        double parMs = msSince(a);
        std::cout << "load: " << loadMs << " ms (" << db.totalChanges() << " changes)\n"
                  << "edges-all sequential: " << seqMs << " ms\n"
                  << "edges-all " << hw << " threads: " << parMs << " ms  (results "
                  << (seq == par ? "match" : "DIFFER") << ")\n";
        // random point queries using binary search
        const wf::Signal& s0 = db.signals()[0];
        std::mt19937_64 rng(1);
        uint64_t sum = 0, v; bool unk;
        a = Clock::now();
        const int Q = 1000000;
        for (int i = 0; i < Q; ++i)
            if (wf::valueAt(s0, rng() % (db.endTime() + 1), v, unk)) sum += v;
        std::cout << Q << " random valueAt queries: " << msSince(a) << " ms (checksum " << sum << ")\n";
    } else {
        usage();
        return 1;
    }
    return 0;
}
