// backend/include/csseek/BKTree.hpp
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace csseek {

class BKTree {
public:
    void insert(const std::string& word, uint32_t frequency);
    std::string suggest(const std::string& word, int max_distance = 2) const;
    size_t size() const { return nodes_.size(); }

    static int levenshtein(const std::string& a, const std::string& b);

private:
    struct BKNode {
        std::string word;
        uint32_t frequency = 0;
        std::unordered_map<int, int32_t> children;  // edit_distance -> node index
    };

    std::vector<BKNode> nodes_;
};

}  // namespace csseek
