// backend/src/BM25Ranker.cpp
#include "csseek/BM25Ranker.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace csseek {

BM25Ranker::BM25Ranker(double k1, double b, double title_weight)
    : k1_(k1), b_(b), title_weight_(title_weight) {}

RankResult BM25Ranker::rank(
    const std::vector<std::string>& query_tokens,
    const InvertedIndex& index,
    const DocumentStore& store,
    const std::string& category,
    int k) const {

    RankResult result;
    if (query_tokens.empty() || index.total_docs() == 0 || k <= 0) {
        return result;
    }

    // Deduplicate query terms so repeated words don't double-score
    std::unordered_set<std::string> unique_terms(query_tokens.begin(), query_tokens.end());

    const double N = static_cast<double>(index.total_docs());
    const double avg_dl = index.avg_doc_length();

    std::unordered_map<uint32_t, double> doc_scores;

    for (const auto& term : unique_terms) {
        const auto* postings = index.get_postings(term);
        if (postings == nullptr) continue;

        double df = static_cast<double>(postings->size());
        double idf = std::log((N - df + 0.5) / (df + 0.5) + 1.0);

        for (size_t i = 0; i < postings->size(); ++i) {
            const Posting& p = (*postings)[i];
            const Document& doc = store.get(p.doc_id);

            if (!category.empty() && doc.category != category) {
                continue;
            }

            double tf = (static_cast<double>(p.title_tf) * title_weight_) +
                        static_cast<double>(p.body_tf);
            double dl = static_cast<double>(doc.title_length) +
                        static_cast<double>(doc.body_length);

            double numerator = tf * (k1_ + 1.0);
            double denominator = tf + k1_ * (1.0 - b_ + b_ * (dl / avg_dl));
            doc_scores[p.doc_id] += idf * (numerator / denominator);
        }
    }

    result.total_hits = doc_scores.size();
    if (result.total_hits == 0) {
        return result;
    }

    // Min-Heap of size k: smallest score sits on top so we can pop it in O(log k)
    struct MinHeapCmp {
        bool operator()(const ScoredDoc& a, const ScoredDoc& b) const {
            return a.score > b.score;
        }
    };

    std::priority_queue<ScoredDoc, std::vector<ScoredDoc>, MinHeapCmp> min_heap;

    for (const auto& entry : doc_scores) {
        ScoredDoc sd{entry.first, entry.second};
        if (static_cast<int>(min_heap.size()) < k) {
            min_heap.push(sd);
        } else if (sd.score > min_heap.top().score) {
            min_heap.pop();
            min_heap.push(sd);
        }
    }

    result.top_k.reserve(min_heap.size());
    while (!min_heap.empty()) {
        result.top_k.push_back(min_heap.top());
        min_heap.pop();
    }
    std::reverse(result.top_k.begin(), result.top_k.end());

    return result;
}

}  // namespace csseek
