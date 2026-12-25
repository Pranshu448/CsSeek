// backend/include/csseek/Trie.hpp
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace csseek {

class Trie {
public:
    Trie();

    void insert(const std::string& word, uint32_t frequency);
    std::vector<std::string> autocomplete(const std::string& prefix, int limit = 5) const;
    size_t node_count() const { return nodes_.size(); }

private:
    static constexpr int ALPHABET_SIZE = 36;  // 'a'-'z' (0-25), '0'-'9' (26-35)

    struct TrieNode {
        std::array<int32_t, ALPHABET_SIZE> children;
        uint32_t frequency = 0;
        bool is_end = false;

        TrieNode() { children.fill(-1); }
    };

    std::vector<TrieNode> nodes_;

    static int char_to_index(char c);
    static char index_to_char(int idx);
    void collect(int32_t node_idx, std::string& current,
                 std::vector<std::pair<uint32_t, std::string>>& results) const;
};

}  // namespace csseek
