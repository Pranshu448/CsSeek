// backend/include/csseek/IRanker.hpp
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "csseek/DocumentStore.hpp"
#include "csseek/InvertedIndex.hpp"

namespace csseek {

struct ScoredDoc {
    uint32_t doc_id = 0;
    double score = 0.0;
};

struct RankResult {
    size_t total_hits = 0;
    std::vector<ScoredDoc> top_k;
};

class IRanker {
public:
    virtual ~IRanker() = default;

    virtual RankResult rank(
        const std::vector<std::string>& query_tokens,
        const InvertedIndex& index,
        const DocumentStore& store,
        const std::string& category,
        int k) const = 0;
};

}  // namespace csseek
