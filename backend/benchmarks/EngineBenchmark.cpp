// backend/benchmarks/EngineBenchmark.cpp
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "csseek/BM25Ranker.hpp"
#include "csseek/DocumentStore.hpp"
#include "csseek/InvertedIndex.hpp"
#include "csseek/SearchEngine.hpp"
#include "csseek/Tokenizer.hpp"

using namespace csseek;

static double percentile(std::vector<double> values, double p) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    size_t idx = static_cast<size_t>((p / 100.0) * static_cast<double>(values.size() - 1));
    return values[idx];
}

int main(int argc, char* argv[]) {
    std::string corpus_path = (argc > 1) ? argv[1] : "../data/cs_corpus.jsonl";

    DocumentStore store;
    if (!store.load_jsonl(corpus_path)) {
        std::cerr << "Failed to load corpus: " << corpus_path << "\n";
        return 1;
    }

    Tokenizer tokenizer;
    std::cout << std::fixed << std::setprecision(3);

    // 1. Multithreaded Indexing Benchmark
    std::cout << "=== 1. Multithreaded Indexing (" << store.size() << " CS papers) ===\n";
    std::vector<int> thread_counts = {1, 2, 4, 8};
    double baseline_ms = 0.0;

    for (size_t i = 0; i < thread_counts.size(); ++i) {
        int threads = thread_counts[i];
        InvertedIndex idx;
        auto t0 = std::chrono::steady_clock::now();
        idx.build(store, tokenizer, threads);
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (threads == 1) baseline_ms = ms;

        std::cout << "  " << threads << " thread(s): " << std::setw(8) << ms
                  << " ms  (" << (baseline_ms / ms) << "x speedup)\n";
    }

    // 2. Cold vs. Warm Query Latency Benchmark
    SearchEngine engine(std::make_unique<BM25Ranker>(), 500);
    engine.init(corpus_path, 4);

    std::vector<std::string> queries = {
        "dijkstra shortest path", "dynamic programming", "graph coloring",
        "neural network", "machine learning", "distributed consensus",
        "b+tree indexing", "query optimization", "tcp/ip routing",
        "cryptography hash", "compiler optimization", "operating system scheduling",
        "reinforcement learning", "convolutional neural", "database transaction",
        "cache coherence", "parallel algorithms", "spanning tree",
        "gradient descent", "binary search tree", "byzantine fault tolerance",
        "natural language processing", "information retrieval", "support vector machine",
        "hash table collision", "memory allocation", "deadlock detection",
        "flow network", "approximation algorithm", "static analysis"
    };

    std::vector<double> cold_latencies;
    std::vector<double> warm_latencies;
    cold_latencies.reserve(queries.size());
    warm_latencies.reserve(queries.size() * 10);

    // Cold pass (cache misses)
    for (size_t i = 0; i < queries.size(); ++i) {
        SearchQuery q;
        q.raw_query = queries[i];
        q.k = 10;
        auto resp = engine.search(q);
        cold_latencies.push_back(resp.latency_ms);
    }

    // Warm pass (10x repeated queries -> LRU cache hits)
    for (int round = 0; round < 10; ++round) {
        for (size_t i = 0; i < queries.size(); ++i) {
            SearchQuery q;
            q.raw_query = queries[i];
            q.k = 10;
            auto resp = engine.search(q);
            warm_latencies.push_back(resp.latency_ms);
        }
    }

    std::cout << "\n=== 2. Search Latency (Top-10 BM25) ===\n";
    std::cout << "  Cold (Cache Miss) | p50: " << percentile(cold_latencies, 50)
              << " ms | p95: " << percentile(cold_latencies, 95)
              << " ms | p99: " << percentile(cold_latencies, 99) << " ms\n";
    std::cout << "  Warm (Cache Hit)  | p50: " << percentile(warm_latencies, 50)
              << " ms | p95: " << percentile(warm_latencies, 95)
              << " ms | p99: " << percentile(warm_latencies, 99) << " ms\n";

    // 3. Autocomplete Latency Benchmark
    std::vector<std::string> prefixes = {
        "alg", "dij", "neu", "dist", "comp", "data", "net", "opt", "gra", "mach"
    };
    std::vector<double> ac_latencies;
    for (int round = 0; round < 50; ++round) {
        for (size_t i = 0; i < prefixes.size(); ++i) {
            auto t0 = std::chrono::steady_clock::now();
            auto res = engine.autocomplete(prefixes[i], 5);
            auto t1 = std::chrono::steady_clock::now();
            (void)res;
            ac_latencies.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
    }

    std::cout << "\n=== 3. Trie Autocomplete Latency (500 lookups) ===\n";
    std::cout << "  p50: " << percentile(ac_latencies, 50)
              << " ms | p95: " << percentile(ac_latencies, 95)
              << " ms | p99: " << percentile(ac_latencies, 99) << " ms\n";

    return 0;
}
