// backend/tests/UnitTests.cpp
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "csseek/BKTree.hpp"
#include "csseek/BM25Ranker.hpp"
#include "csseek/DocumentStore.hpp"
#include "csseek/InvertedIndex.hpp"
#include "csseek/LRUCache.hpp"
#include "csseek/SearchEngine.hpp"
#include "csseek/SnippetGenerator.hpp"
#include "csseek/Tokenizer.hpp"
#include "csseek/Trie.hpp"

using namespace csseek;

void test_tokenizer() {
    Tokenizer tok;
    auto tokens = tok.tokenize("Fast C++ and B+Tree indexing over TCP/IP in Node.js!");

    bool has_cpp = false;
    bool has_bplustree = false;
    bool has_tcpip = false;
    bool has_nodejs = false;
    bool has_stopword = false;

    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i] == "cpp") has_cpp = true;
        if (tokens[i] == "bplustree") has_bplustree = true;
        if (tokens[i] == "tcpip") has_tcpip = true;
        if (tokens[i] == "nodejs") has_nodejs = true;
        if (tokens[i] == "and" || tokens[i] == "in") has_stopword = true;
    }

    assert(has_cpp);
    assert(has_bplustree);
    assert(has_tcpip);
    assert(has_nodejs);
    assert(!has_stopword);
    std::cout << "[PASS] test_tokenizer\n";
}

void test_trie() {
    Trie trie;
    trie.insert("algorithm", 500);
    trie.insert("algorithms", 800);
    trie.insert("algebra", 200);
    trie.insert("alpha", 50);

    auto res = trie.autocomplete("alg", 2);
    assert(res.size() == 2);
    assert(res[0] == "algorithms");  // highest frequency first
    assert(res[1] == "algorithm");

    auto empty = trie.autocomplete("xyz", 5);
    assert(empty.empty());
    std::cout << "[PASS] test_trie\n";
}

void test_bktree() {
    assert(BKTree::levenshtein("dijkstra", "dijktra") == 1);
    assert(BKTree::levenshtein("algorithm", "algoritm") == 1);
    assert(BKTree::levenshtein("kitten", "sitting") == 3);

    BKTree tree;
    tree.insert("dijkstra", 400);
    tree.insert("algorithm", 1000);
    tree.insert("algebra", 300);

    assert(tree.suggest("dijktra", 2) == "dijkstra");
    assert(tree.suggest("algoritm", 2) == "algorithm");
    assert(tree.suggest("zzzzzzzz", 2).empty());
    std::cout << "[PASS] test_bktree\n";
}

void test_lru_cache() {
    LRUCache<std::string, int> cache(2);
    cache.put("a", 1);
    cache.put("b", 2);

    int val = 0;
    assert(cache.get("a", val) && val == 1);  // "a" becomes MRU, "b" is LRU
    cache.put("c", 3);                        // evicts "b"

    assert(!cache.get("b", val));
    assert(cache.get("a", val) && val == 1);
    assert(cache.get("c", val) && val == 3);
    assert(cache.size() == 2);
    assert(cache.hits() == 3);
    assert(cache.misses() == 1);
    std::cout << "[PASS] test_lru_cache\n";
}

void test_index_and_bm25() {
    const std::string tmp_path = "test_fixture.jsonl";
    {
        std::ofstream out(tmp_path);
        out << R"({"id":"0001","title":"Dijkstra Shortest Path","abstract":"Graph traversal using priority queues.","cat":"cs.DS"})" << "\n";
        out << R"({"id":"0002","title":"Database Storage Engines","abstract":"Using Dijkstra ideas inside graph databases.","cat":"cs.DB"})" << "\n";
        out << R"({"id":"0003","title":"Distributed Consensus Protocols","abstract":"Raft and Paxos fault tolerance.","cat":"cs.DC"})" << "\n";
    }

    DocumentStore store;
    assert(store.load_jsonl(tmp_path));
    assert(store.size() == 3);

    Tokenizer tok;
    InvertedIndex idx1;
    InvertedIndex idx4;
    idx1.build(store, tok, 1);
    idx4.build(store, tok, 4);

    // 1-thread and 4-thread builds must produce identical vocabulary and doc counts
    assert(idx1.vocab_size() == idx4.vocab_size());
    assert(idx1.total_docs() == idx4.total_docs());

    // Title match (doc 0) must outrank body-only match (doc 1) for "dijkstra"
    BM25Ranker ranker;
    auto ranked = ranker.rank({"dijkstra"}, idx4, store, "", 5);
    assert(ranked.total_hits == 2);
    assert(ranked.top_k[0].doc_id == 0);
    assert(ranked.top_k[0].score > ranked.top_k[1].score);

    // End-to-end SearchEngine check: 0-hit queries must not be cached
    SearchEngine engine(std::make_unique<BM25Ranker>(), 10);
    assert(engine.init(tmp_path, 2));

    SearchQuery miss_q;
    miss_q.raw_query = "nonexistenttermxyz";
    auto r1 = engine.search(miss_q);
    auto r2 = engine.search(miss_q);
    assert(r1.total_hits == 0);
    assert(!r2.cache_hit);

    std::remove(tmp_path.c_str());
    std::cout << "[PASS] test_index_and_bm25\n";
}

void test_snippet_generator() {
    SnippetGenerator gen;
    std::string text =
        "This paper investigates modern concurrency control protocols in relational "
        "databases with a focus on B+Tree latching and lock-free traversal.";
    std::string snip = gen.generate(text, {"latching"}, 80);
    assert(!snip.empty());
    assert(snip.find("latching") != std::string::npos);
    std::cout << "[PASS] test_snippet_generator\n";
}

int main() {
    test_tokenizer();
    test_trie();
    test_bktree();
    test_lru_cache();
    test_index_and_bm25();
    test_snippet_generator();

    std::cout << "\nAll CSSeek unit tests passed!\n";
    return 0;
}
