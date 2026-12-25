// backend/src/BKTree.cpp
#include "csseek/BKTree.hpp"

#include <algorithm>
#include <stack>

namespace csseek {

int BKTree::levenshtein(const std::string& a, const std::string& b) {
    size_t m = a.size();
    size_t n = b.size();
    if (m == 0) return static_cast<int>(n);
    if (n == 0) return static_cast<int>(m);

    std::vector<int> prev(n + 1);
    std::vector<int> curr(n + 1);

    for (size_t j = 0; j <= n; ++j) {
        prev[j] = static_cast<int>(j);
    }

    for (size_t i = 1; i <= m; ++i) {
        curr[0] = static_cast<int>(i);
        for (size_t j = 1; j <= n; ++j) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int del_cost = prev[j] + 1;
            int ins_cost = curr[j - 1] + 1;
            int sub_cost = prev[j - 1] + cost;
            curr[j] = std::min({del_cost, ins_cost, sub_cost});
        }
        std::swap(prev, curr);
    }

    return prev[n];
}

void BKTree::insert(const std::string& word, uint32_t frequency) {
    if (word.empty()) return;

    if (nodes_.empty()) {
        BKNode root;
        root.word = word;
        root.frequency = frequency;
        nodes_.push_back(std::move(root));
        return;
    }

    int32_t curr = 0;
    while (true) {
        int dist = levenshtein(word, nodes_[curr].word);
        if (dist == 0) {
            if (frequency > nodes_[curr].frequency) {
                nodes_[curr].frequency = frequency;
            }
            return;
        }

        auto it = nodes_[curr].children.find(dist);
        if (it == nodes_[curr].children.end()) {
            int32_t new_idx = static_cast<int32_t>(nodes_.size());
            nodes_[curr].children[dist] = new_idx;
            BKNode node;
            node.word = word;
            node.frequency = frequency;
            nodes_.push_back(std::move(node));
            return;
        }
        curr = it->second;
    }
}

std::string BKTree::suggest(const std::string& word, int max_distance) const {
    if (nodes_.empty() || word.empty()) return "";

    std::string best_word;
    int best_dist = max_distance + 1;
    uint32_t best_freq = 0;

    std::stack<int32_t> stack;
    stack.push(0);

    while (!stack.empty()) {
        int32_t idx = stack.top();
        stack.pop();

        const BKNode& node = nodes_[idx];
        int dist = levenshtein(word, node.word);

        if (dist <= max_distance) {
            if (dist < best_dist || (dist == best_dist && node.frequency > best_freq)) {
                best_dist = dist;
                best_freq = node.frequency;
                best_word = node.word;
            }
        }

        int low = dist - max_distance;
        int high = dist + max_distance;
        for (const auto& edge : node.children) {
            if (edge.first >= low && edge.first <= high) {
                stack.push(edge.second);
            }
        }
    }

    return best_word;
}

}  // namespace csseek
