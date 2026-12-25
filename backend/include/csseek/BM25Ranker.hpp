// backend/include/csseek/BM25Ranker.hpp
#pragma once

#include "csseek/IRanker.hpp"

namespace csseek {

class BM25Ranker : public IRanker {
public:
    BM25Ranker(double k1 = 1.5, double b = 0.75, double title_weight = 2.5);

    RankResult rank(
        const std::vector<std::string>& query_tokens,
        const InvertedIndex& index,
        const DocumentStore& store,
        const std::string& category,
        int k) const override;

private:
    double k1_;
    double b_;
    double title_weight_;
};

}  // namespace csseek
