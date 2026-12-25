// backend/src/Trie.cpp
#include "csseek/Trie.hpp"

#include <algorithm>
#include <cctype>

namespace csseek {

Trie::Trie() {
    nodes_.reserve(100000);
    nodes_.emplace_back();  // root at index 0
}

int Trie::char_to_index(char c) {
    unsigned char ch = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(c)));
    if (ch >= 'a' && ch <= 'z') return ch - 'a';
    if (ch >= '0' && ch <= '9') return 26 + (ch - '0');
    return -1;
}

char Trie::index_to_char(int idx) {
    if (idx < 26) return static_cast<char>('a' + idx);
    return static_cast<char>('0' + (idx - 26));
}

void Trie::insert(const std::string& word, uint32_t frequency) {
    int32_t curr = 0;
    for (size_t i = 0; i < word.size(); ++i) {
        int idx = char_to_index(word[i]);
        if (idx < 0) return;  // skip words with non-alphanumeric chars

        if (nodes_[curr].children[idx] == -1) {
            int32_t new_node_idx = static_cast<int32_t>(nodes_.size());
            nodes_[curr].children[idx] = new_node_idx;
            nodes_.emplace_back();
        }
        curr = nodes_[curr].children[idx];
    }
    nodes_[curr].is_end = true;
    nodes_[curr].frequency = frequency;
}

void Trie::collect(int32_t node_idx, std::string& current,
                   std::vector<std::pair<uint32_t, std::string>>& results) const {
    const TrieNode& node = nodes_[node_idx];
    if (node.is_end) {
        results.push_back({node.frequency, current});
    }

    for (int i = 0; i < ALPHABET_SIZE; ++i) {
        int32_t child = node.children[i];
        if (child != -1) {
            current.push_back(index_to_char(i));
            collect(child, current, results);
            current.pop_back();
        }
    }
}

std::vector<std::string> Trie::autocomplete(const std::string& prefix, int limit) const {
    if (prefix.empty() || limit <= 0) return {};

    std::string clean_prefix;
    int32_t curr = 0;

    for (size_t i = 0; i < prefix.size(); ++i) {
        int idx = char_to_index(prefix[i]);
        if (idx < 0) return {};

        int32_t next = nodes_[curr].children[idx];
        if (next == -1) return {};

        clean_prefix.push_back(index_to_char(idx));
        curr = next;
    }

    std::vector<std::pair<uint32_t, std::string>> matches;
    collect(curr, clean_prefix, matches);

    // Sort by highest frequency first, then alphabetically
    std::sort(matches.begin(), matches.end(),
              [](const std::pair<uint32_t, std::string>& a,
                 const std::pair<uint32_t, std::string>& b) {
                  if (a.first != b.first) return a.first > b.first;
                  return a.second < b.second;
              });

    std::vector<std::string> suggestions;
    int count = std::min(limit, static_cast<int>(matches.size()));
    suggestions.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        suggestions.push_back(matches[static_cast<size_t>(i)].second);
    }
    return suggestions;
}

}  // namespace csseek
