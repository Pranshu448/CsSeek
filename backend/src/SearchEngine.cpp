// backend/src/SearchEngine.cpp
#include "csseek/SearchEngine.hpp"

#include <algorithm>
#include <chrono>

namespace csseek {

SearchEngine::SearchEngine(std::unique_ptr<IRanker> ranker, size_t cache_capacity)
    : cache_(cache_capacity), ranker_(std::move(ranker)) {}

bool SearchEngine::init(const std::string& corpus_path, int num_threads) {
    auto t0 = std::chrono::steady_clock::now();
    if (!store_.load_jsonl(corpus_path)) {
        return false;
    }
    auto t1 = std::chrono::steady_clock::now();

    index_.build(store_, tokenizer_, num_threads);
    auto t2 = std::chrono::steady_clock::now();

    for (const auto& entry : index_.raw_index()) {
        uint32_t doc_freq = static_cast<uint32_t>(entry.second.size());
        trie_.insert(entry.first, doc_freq);
        if (doc_freq >= 3) {
            bktree_.insert(entry.first, doc_freq);
        }
    }

    auto t3 = std::chrono::steady_clock::now();

    load_time_ms_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
    index_time_ms_ = std::chrono::duration<double, std::milli>(t2 - t1).count();
    aux_build_time_ms_ = std::chrono::duration<double, std::milli>(t3 - t2).count();

    return true;
}

SearchResponse SearchEngine::search(const SearchQuery& query) {
    auto start = std::chrono::steady_clock::now();

    int k = std::clamp(query.k, 1, 50);
    int page = std::max(1, query.page);

    std::string cache_key = query.raw_query + "|" + query.category + "|" +
                            std::to_string(k) + "|" + std::to_string(page);

    SearchResponse response;
    if (cache_.get(cache_key, response)) {
        auto end = std::chrono::steady_clock::now();
        response.cache_hit = true;
        response.latency_ms = std::chrono::duration<double, std::milli>(end - start).count();
        return response;
    }

    auto tokens = tokenizer_.tokenize(query.raw_query);
    if (tokens.empty()) {
        auto end = std::chrono::steady_clock::now();
        response.latency_ms = std::chrono::duration<double, std::milli>(end - start).count();
        return response;
    }

    // Dynamic spelling correction for any token not found in the index
    bool had_typo = false;
    std::vector<std::string> corrected_tokens;
    corrected_tokens.reserve(tokens.size());

    for (size_t i = 0; i < tokens.size(); ++i) {
        const auto* postings = index_.get_postings(tokens[i]);
        if (postings != nullptr && postings->size() >= 3) {
            corrected_tokens.push_back(tokens[i]);
        } else {
            std::string suggestion = bktree_.suggest(tokens[i], 2);
            if (!suggestion.empty() && suggestion != tokens[i]) {
                had_typo = true;
                corrected_tokens.push_back(suggestion);
            } else {
                corrected_tokens.push_back(tokens[i]);
            }
        }
    }


    if (had_typo) {
        for (size_t i = 0; i < corrected_tokens.size(); ++i) {
            if (i > 0) response.did_you_mean += " ";
            response.did_you_mean += corrected_tokens[i];
        }
    }

    int needed = page * k;
    RankResult ranked = ranker_->rank(tokens, index_, store_, query.category, needed);
    response.total_hits = ranked.total_hits;

    size_t offset = static_cast<size_t>((page - 1) * k);
    if (offset < ranked.top_k.size()) {
        size_t limit = std::min(ranked.top_k.size(), offset + static_cast<size_t>(k));
        response.results.reserve(limit - offset);

        for (size_t i = offset; i < limit; ++i) {
            const Document& doc = store_.get(ranked.top_k[i].doc_id);
            SearchResult sr;
            sr.doc_id = doc.doc_id;
            sr.arxiv_id = doc.arxiv_id;
            sr.title = doc.title;
            sr.category = doc.category;
            sr.score = ranked.top_k[i].score;
            sr.snippet = snippet_gen_.generate(doc.abstract_text, tokens);
            response.results.push_back(std::move(sr));
        }
    }

    auto end = std::chrono::steady_clock::now();
    response.cache_hit = false;
    response.latency_ms = std::chrono::duration<double, std::milli>(end - start).count();

    if (response.total_hits > 0) {
        cache_.put(cache_key, response);
    }
    return response;

}

std::vector<std::string> SearchEngine::autocomplete(const std::string& input, int limit) const {
    if (input.empty()) return {};

    // Support multi-word queries by autocompleting the last word
    size_t last_space = input.rfind(' ');
    std::string prefix_head;
    std::string active_word = input;

    if (last_space != std::string::npos) {
        prefix_head = input.substr(0, last_space + 1);
        active_word = input.substr(last_space + 1);
    }

    if (active_word.empty()) return {};

    auto completions = trie_.autocomplete(active_word, limit);
    if (!prefix_head.empty()) {
        for (size_t i = 0; i < completions.size(); ++i) {
            completions[i] = prefix_head + completions[i];
        }
    }
    return completions;
}

EngineStats SearchEngine::stats() const {
    EngineStats s;
    s.total_docs = index_.total_docs();
    s.vocab_size = index_.vocab_size();
    s.trie_nodes = trie_.node_count();
    s.load_time_ms = load_time_ms_;
    s.index_time_ms = index_time_ms_;
    s.aux_build_time_ms = aux_build_time_ms_;
    s.cache_size = cache_.size();
    s.cache_hits = cache_.hits();
    s.cache_misses = cache_.misses();
    return s;
}

}  // namespace csseek
