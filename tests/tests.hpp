#include <cassert>
#include <iostream>
#include <sstream>

#include "../src/query.hpp"
#include "../src/vcd.hpp"

static const char* kVcd =
    "$timescale 1ns $end\n"
    "$scope module top $end\n"
    "$var wire 1 ! clk $end\n"
    "$var wire 1 \" rst $end\n"
    "$var wire 4 # cnt [3:0] $end\n"
    "$upscope $end\n"
    "$enddefinitions $end\n"
    "#0\n$dumpvars\n0!\n1\"\nb0000 #\n$end\n"
    "#5\n1!\n"
    "#10\n0!\n0\"\nb0001 #\n"
    "#15\n1!\n"
    "#20\n0!\nb0010 #\n";

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL line " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)

int main() {
    wf::Database db;
    std::string err;
    std::istringstream in(kVcd);
    CHECK(db.load(in, err));
    CHECK(db.signals().size() == 3);
    CHECK(db.endTime() == 20);

    const wf::Signal* clk = db.find("clk");
    const wf::Signal* rst = db.find("top.rst");
    const wf::Signal* cnt = db.find("cnt");
    CHECK(clk && rst && cnt);

    uint64_t v; bool unk;
    CHECK(wf::valueAt(*cnt, 0, v, unk) && v == 0);
    CHECK(wf::valueAt(*cnt, 12, v, unk) && v == 1);
    CHECK(wf::valueAt(*cnt, 20, v, unk) && v == 2);
    CHECK(wf::valueAt(*clk, 7, v, unk) && v == 1);

    CHECK(wf::countRisingEdges(*clk) == 2);

    auto r = wf::changesInRange(*cnt, 0, 10);
    CHECK(r.second - r.first == 2);
    r = wf::changesInRange(*cnt, 11, 14);
    CHECK(r.second - r.first == 0);

    auto iv = wf::whenBoth(*clk, 1, *rst, 1, db.endTime());   // clk=1 & rst=1
    CHECK(iv.size() == 1 && iv[0].start == 5 && iv[0].end == 10);
    iv = wf::whenBoth(*clk, 1, *rst, 0, db.endTime());        // clk=1 & rst=0
    CHECK(iv.size() == 1 && iv[0].start == 15 && iv[0].end == 20);

    auto seq = wf::countRisingEdgesAll(db, 1);
    auto par = wf::countRisingEdgesAll(db, 4);
    CHECK(seq == par);

    std::istringstream bad("not a vcd file\n");
    wf::Database db2;
    CHECK(!db2.load(bad, err));

    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? 0 : 1;
}
