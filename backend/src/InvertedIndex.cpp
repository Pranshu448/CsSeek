// backend/src/InvertedIndex.cpp
#include "csseek/InvertedIndex.hpp"

#include <algorithm>
#include <thread>

namespace csseek {

void InvertedIndex::build(DocumentStore& store, const Tokenizer& tokenizer, int num_threads) {
    index_.clear();
    total_docs_ = store.size();
    if (total_docs_ == 0) {
        avg_doc_length_ = 0.0;
        return;
    }

    int threads = std::max(1, num_threads);
    if (static_cast<size_t>(threads) > total_docs_) {
        threads = static_cast<int>(total_docs_);
    }

    using LocalMap = std::unordered_map<std::string, std::vector<Posting>>;
    std::vector<LocalMap> local_maps(static_cast<size_t>(threads));
    std::vector<uint64_t> local_total_lengths(static_cast<size_t>(threads), 0);
    std::vector<std::thread> workers;

    size_t chunk_size = (total_docs_ + static_cast<size_t>(threads) - 1) / static_cast<size_t>(threads);

    for (int t = 0; t < threads; ++t) {
        size_t start_id = static_cast<size_t>(t) * chunk_size;
        size_t end_id = std::min(start_id + chunk_size, total_docs_);
        if (start_id >= end_id) continue;

        workers.emplace_back([&, t, start_id, end_id]() {
            LocalMap& my_map = local_maps[static_cast<size_t>(t)];
            uint64_t my_length_sum = 0;

            for (size_t id = start_id; id < end_id; ++id) {
                Document& doc = store.get_mutable(static_cast<uint32_t>(id));

                auto title_tokens = tokenizer.tokenize(doc.title);
                auto body_tokens = tokenizer.tokenize(doc.abstract_text);

                doc.title_length = static_cast<uint16_t>(title_tokens.size());
                doc.body_length = static_cast<uint16_t>(body_tokens.size());
                my_length_sum += static_cast<uint64_t>(doc.title_length) + doc.body_length;

                // Count term frequencies for this single document
                std::unordered_map<std::string, std::pair<uint16_t, uint16_t>> tf_counts;
                for (size_t i = 0; i < title_tokens.size(); ++i) {
                    tf_counts[title_tokens[i]].first++;
                }
                for (size_t i = 0; i < body_tokens.size(); ++i) {
                    tf_counts[body_tokens[i]].second++;
                }

                for (const auto& entry : tf_counts) {
                    Posting p;
                    p.doc_id = doc.doc_id;
                    p.title_tf = entry.second.first;
                    p.body_tf = entry.second.second;
                    my_map[entry.first].push_back(p);
                }
            }

            local_total_lengths[static_cast<size_t>(t)] = my_length_sum;
        });
    }

    for (size_t i = 0; i < workers.size(); ++i) {
        workers[i].join();
    }

    // Merge thread-local maps in order (preserves ascending doc_id order)
    uint64_t total_length = 0;
    for (int t = 0; t < threads; ++t) {
        total_length += local_total_lengths[static_cast<size_t>(t)];
        for (auto& entry : local_maps[static_cast<size_t>(t)]) {
            auto& target_list = index_[entry.first];
            target_list.insert(target_list.end(), entry.second.begin(), entry.second.end());
        }
    }

    avg_doc_length_ = static_cast<double>(total_length) / static_cast<double>(total_docs_);
}

const std::vector<Posting>* InvertedIndex::get_postings(const std::string& term) const {
    auto it = index_.find(term);
    if (it == index_.end()) {
        return nullptr;
    }
    return &it->second;
}

bool InvertedIndex::contains(const std::string& term) const {
    return index_.find(term) != index_.end();
}

}  // namespace csseek
