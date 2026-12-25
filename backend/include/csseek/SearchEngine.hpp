// backend/include/csseek/SearchEngine.hpp
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "csseek/BKTree.hpp"
#include "csseek/DocumentStore.hpp"
#include "csseek/IRanker.hpp"
#include "csseek/InvertedIndex.hpp"
#include "csseek/LRUCache.hpp"
#include "csseek/SnippetGenerator.hpp"
#include "csseek/Tokenizer.hpp"
#include "csseek/Trie.hpp"
#include "csseek/Types.hpp"

namespace csseek {

struct EngineStats {
    size_t total_docs = 0;
    size_t vocab_size = 0;
    size_t trie_nodes = 0;
    double load_time_ms = 0.0;
    double index_time_ms = 0.0;
    double aux_build_time_ms = 0.0;
    size_t cache_size = 0;
    uint64_t cache_hits = 0;
    uint64_t cache_misses = 0;
};

class SearchEngine {
public:
    explicit SearchEngine(std::unique_ptr<IRanker> ranker, size_t cache_capacity = 500);

    bool init(const std::string& corpus_path, int num_threads = 4);

    SearchResponse search(const SearchQuery& query);
    std::vector<std::string> autocomplete(const std::string& input, int limit = 5) const;
    EngineStats stats() const;

private:
    DocumentStore store_;
    Tokenizer tokenizer_;
    InvertedIndex index_;
    Trie trie_;
    BKTree bktree_;
    SnippetGenerator snippet_gen_;
    LRUCache<std::string, SearchResponse> cache_;
    std::unique_ptr<IRanker> ranker_;

    double load_time_ms_ = 0.0;
    double index_time_ms_ = 0.0;
    double aux_build_time_ms_ = 0.0;
};

}  // namespace csseek
