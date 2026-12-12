// vcdgen: write a large synthetic VCD file for testing/benchmarking.
// Usage: vcdgen <num_signals> <num_steps> > out.vcd
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

static std::string idCode(size_t n) {  // printable id codes: !, ", #, ... then 2 chars
    std::string s;
    do { s.push_back(static_cast<char>('!' + n % 94)); n /= 94; } while (n > 0);
    return s;
}

int main(int argc, char** argv) {
    size_t nSig = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200;
    size_t steps = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 200000;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> uni(0.0, 1.0);

    std::printf("$timescale 1ns $end\n$scope module top $end\n");
    for (size_t i = 0; i < nSig; ++i) {
        bool bus = (i % 8 == 7);  // every 8th signal is an 8-bit counter
        std::string name = (i == 0) ? "clk" : (bus ? "cnt" : "sig") + std::to_string(i);
        std::printf("$var wire %d %s %s $end\n", bus ? 8 : 1, idCode(i).c_str(), name.c_str());
    }
    std::printf("$upscope $end\n$enddefinitions $end\n");

    std::vector<int> bit(nSig, 0);
    std::vector<unsigned> counter(nSig, 0);
    for (size_t t = 0; t < steps; ++t) {
        std::printf("#%zu\n", t * 5);
        for (size_t i = 0; i < nSig; ++i) {
            if (i == 0) {                              // clock toggles every step
                bit[0] ^= 1;
                std::printf("%d%s\n", bit[0], idCode(0).c_str());
            } else if (i % 8 == 7) {                   // counter increments every 4 steps
                if (t % 4 == 0) {
                    counter[i] = (counter[i] + 1) & 0xFF;
                    std::string b;
                    for (int k = 7; k >= 0; --k) b.push_back(((counter[i] >> k) & 1) ? '1' : '0');
                    std::printf("b%s %s\n", b.c_str(), idCode(i).c_str());
                }
            } else if (uni(rng) < 0.02) {              // random 1-bit signals toggle rarely
                bit[i] ^= 1;
                std::printf("%d%s\n", bit[i], idCode(i).c_str());
            }
        }
    }
    return 0;
}
