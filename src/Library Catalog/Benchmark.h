#pragma once
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "Catalog.h"
#include "LinkedList.h"
#include "HashTable.h"
#include "AVLTree.h"

// 1 = Linked List, 2 = Hash Table, 3 = AVL Tree
inline Catalog* makeCatalog(int which)
{
    if (which == 1) return new LinkedList();
    if (which == 2) return new HashTable();
    return new AVLTree();
}

inline const char* catalogName(int which)
{
    if (which == 1) return "LinkedList";
    if (which == 2) return "HashTable";
    return "AVLTree";
}

struct BenchResult {
    std::string name;
    int n;
    double insertMs, searchMs, rangeMs, mixedMs, deleteMs;
    double memoryMB;
    long long rangeHits;   // sanity check: must be identical for all three structures
};

typedef std::chrono::steady_clock Clock;

inline double elapsedMs(Clock::time_point t0)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

struct MixedOp {
    char type;   // 'S' search, 'I' insert, 'D' delete
    int idx;     // index into the book vector
};

inline BenchResult runBenchmark(int which, const std::vector<Book>& all, int n, unsigned seed = 42)
{
    const int SEARCHES = 10000;
    const int RANGE_QUERIES = 100;
    const int MIXED_OPS = 10000;

    std::mt19937 rng(seed);
    BenchResult r;
    r.name = catalogName(which);
    r.n = n;

    // ---- prepare workloads ----
    std::vector<int> searchIdx(SEARCHES);
    for (int i = 0; i < SEARCHES; i++) searchIdx[i] = rng() % n;

    std::vector<long long> keys;
    keys.reserve(n);
    for (int i = 0; i < n; i++) keys.push_back(all[i].isbn);
    std::sort(keys.begin(), keys.end());

    int width = std::max(1, n / 100);                       // each range covers about 1% of the keys
    std::vector<std::pair<long long, long long>> ranges(RANGE_QUERIES);
    for (int i = 0; i < RANGE_QUERIES; i++) {
        int a = rng() % n;
        int b = std::min(a + width, n - 1);
        ranges[i] = std::make_pair(keys[a], keys[b]);
    }

    // mixed workload: 60% search, 20% insert (of a previously removed book), 20% delete
    std::vector<int> present(n), absent;
    for (int i = 0; i < n; i++) present[i] = i;
    std::vector<MixedOp> ops;
    ops.reserve(MIXED_OPS);
    for (int i = 0; i < MIXED_OPS; i++) {
        int roll = rng() % 100;
        if (roll < 60 || (roll < 80 && absent.empty()) || (roll >= 80 && present.empty())) {
            ops.push_back({ 'S', present.empty() ? 0 : present[rng() % present.size()] });
        }
        else if (roll < 80) {
            int p = rng() % absent.size();
            int idx = absent[p];
            absent[p] = absent.back(); absent.pop_back();
            present.push_back(idx);
            ops.push_back({ 'I', idx });
        }
        else {
            int p = rng() % present.size();
            int idx = present[p];
            present[p] = present.back(); present.pop_back();
            absent.push_back(idx);
            ops.push_back({ 'D', idx });
        }
    }

    // keys to delete at the end: 10% of N, taken from what is still present
    std::vector<int> toDelete = present;
    std::shuffle(toDelete.begin(), toDelete.end(), rng);
    if ((int)toDelete.size() > n / 10) toDelete.resize(n / 10);

    // ---- timed phases ----
    Catalog* c = makeCatalog(which);
    volatile long long sink = 0;   // stops the compiler optimising searches away

    Clock::time_point t0 = Clock::now();
    for (int i = 0; i < n; i++) c->insert(all[i]);
    r.insertMs = elapsedMs(t0);

    r.memoryMB = c->memoryBytes() / (1024.0 * 1024.0);

    t0 = Clock::now();
    for (int i = 0; i < SEARCHES; i++)
        if (c->search(all[searchIdx[i]].isbn) != nullptr) sink = sink + 1;
    r.searchMs = elapsedMs(t0);

    long long hits = 0;
    t0 = Clock::now();
    for (int i = 0; i < RANGE_QUERIES; i++)
        hits += c->rangeQuery(ranges[i].first, ranges[i].second);
    r.rangeMs = elapsedMs(t0);
    r.rangeHits = hits;

    t0 = Clock::now();
    for (size_t i = 0; i < ops.size(); i++) {
        const Book& b = all[ops[i].idx];
        if (ops[i].type == 'S') { if (c->search(b.isbn)) sink = sink + 1; }
        else if (ops[i].type == 'I') c->insert(b);
        else c->remove(b.isbn);
    }
    r.mixedMs = elapsedMs(t0);

    t0 = Clock::now();
    for (size_t i = 0; i < toDelete.size(); i++) c->remove(all[toDelete[i]].isbn);
    r.deleteMs = elapsedMs(t0);

    delete c;
    return r;
}

inline void printHeader()
{
    std::cout << std::left << std::setw(12) << "Structure" << std::right
        << std::setw(9) << "N" << std::setw(12) << "Insert(ms)" << std::setw(12) << "Search(ms)"
        << std::setw(11) << "Range(ms)" << std::setw(11) << "Mixed(ms)" << std::setw(12) << "Delete(ms)"
        << std::setw(10) << "Mem(MB)" << std::setw(12) << "RangeHits" << "\n";
}

inline void printResult(const BenchResult& r)
{
    std::cout << std::left << std::setw(12) << r.name << std::right << std::fixed << std::setprecision(2)
        << std::setw(9) << r.n << std::setw(12) << r.insertMs << std::setw(12) << r.searchMs
        << std::setw(11) << r.rangeMs << std::setw(11) << r.mixedMs << std::setw(12) << r.deleteMs
        << std::setw(10) << r.memoryMB << std::setw(12) << r.rangeHits << std::endl;
}

// Runs every structure at every size and writes the CSV (one row per structure per size).
inline void runAllBenchmarks(const std::vector<Book>& all, const std::vector<int>& sizes, const std::string& csvPath)
{
    std::ofstream csv(csvPath);
    bool csvOk = csv.is_open();
    if (!csvOk) std::cout << "Warning: could not write " << csvPath << " (results shown on screen only)\n";
    else csv << "structure,n,insert_ms,search_ms,range_ms,mixed_ms,delete_ms,memory_mb,range_hits\n";

    printHeader();
    for (size_t s = 0; s < sizes.size(); s++) {
        int n = sizes[s];
        if (n > (int)all.size()) { std::cout << "Skipping N=" << n << " (only " << all.size() << " books loaded)\n"; continue; }
        for (int which = 1; which <= 3; which++) {
            std::cout << "  running " << catalogName(which) << " N=" << n << " ...\r" << std::flush;
            BenchResult r = runBenchmark(which, all, n);
            printResult(r);
            if (csvOk) {
                csv << r.name << "," << r.n << "," << r.insertMs << "," << r.searchMs << "," << r.rangeMs << ","
                    << r.mixedMs << "," << r.deleteMs << "," << r.memoryMB << "," << r.rangeHits << "\n";
                csv.flush();   // keep partial results if you stop a long run
            }
        }
    }
    if (csvOk) std::cout << "\nSaved: " << csvPath << "\n";
}