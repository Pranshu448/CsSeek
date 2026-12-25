// backend/include/csseek/InvertedIndex.hpp
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "csseek/DocumentStore.hpp"
#include "csseek/Tokenizer.hpp"
#include "csseek/Types.hpp"

namespace csseek {

class InvertedIndex {
public:
    void build(DocumentStore& store, const Tokenizer& tokenizer, int num_threads = 4);

    const std::vector<Posting>* get_postings(const std::string& term) const;
    bool contains(const std::string& term) const;

    size_t total_docs() const { return total_docs_; }
    size_t vocab_size() const { return index_.size(); }
    double avg_doc_length() const { return avg_doc_length_; }

    const std::unordered_map<std::string, std::vector<Posting>>& raw_index() const {
        return index_;
    }

private:
    std::unordered_map<std::string, std::vector<Posting>> index_;
    size_t total_docs_ = 0;
    double avg_doc_length_ = 0.0;
};

}  // namespace csseek
