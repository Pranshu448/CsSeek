// backend/src/SnippetGenerator.cpp
#include "csseek/SnippetGenerator.hpp"

#include <algorithm>
#include <cctype>

namespace csseek {

std::string SnippetGenerator::generate(const std::string& text,
                                       const std::vector<std::string>& query_tokens,
                                       size_t max_len) const {
    if (text.empty()) return "";
    if (text.size() <= max_len) return text;

    // Lowercase copy to locate the earliest matching query token
    std::string lower_text;
    lower_text.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        lower_text.push_back(static_cast<char>(std::tolower(ch)));
    }

    size_t best_pos = std::string::npos;
    for (size_t i = 0; i < query_tokens.size(); ++i) {
        size_t pos = lower_text.find(query_tokens[i]);
        if (pos != std::string::npos && pos < best_pos) {
            best_pos = pos;
        }
    }

    size_t start = 0;
    if (best_pos != std::string::npos && best_pos > max_len / 3) {
        start = best_pos - (max_len / 3);
        // Snap forward to the next space so we don't slice mid-word
        size_t space_pos = text.find(' ', start);
        if (space_pos != std::string::npos && space_pos < best_pos) {
            start = space_pos + 1;
        }
    }

    size_t end = std::min(text.size(), start + max_len);
    if (end < text.size()) {
        size_t last_space = text.rfind(' ', end);
        if (last_space != std::string::npos && last_space > start) {
            end = last_space;
        }
    }

    std::string snippet;
    if (start > 0) snippet += "...";
    snippet += text.substr(start, end - start);
    if (end < text.size()) snippet += "...";

    return snippet;
}

}  // namespace csseek
