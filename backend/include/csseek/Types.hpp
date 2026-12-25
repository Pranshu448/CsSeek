#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace csseek {

struct Document {
    uint32_t doc_id = 0;
    std::string arxiv_id;
    std::string title;
    std::string abstract_text;
    std::string category;
    uint16_t title_length = 0;
    uint16_t body_length = 0;
};

struct Posting {
    uint32_t doc_id = 0;
    uint16_t title_tf = 0;
    uint16_t body_tf = 0;
};

struct SearchQuery {
    std::string raw_query;
    std::string category;  // empty = search all CS categories
    int k = 10;
    int page = 1;
};

struct SearchResult {
    uint32_t doc_id = 0;
    std::string arxiv_id;
    std::string title;
    std::string category;
    std::string snippet;
    double score = 0.0;
};

struct SearchResponse {
    double latency_ms = 0.0;
    bool cache_hit = false;
    std::string did_you_mean;
    size_t total_hits = 0;
    std::vector<SearchResult> results;
};

}  // namespace csseek
