// backend/src/Tokenizer.cpp
#include "csseek/Tokenizer.hpp"

#include <cctype>

namespace csseek {

Tokenizer::Tokenizer() {
    stop_words_ = {
        "a", "an", "and", "are", "as", "at", "be", "by", "for", "from",
        "has", "have", "he", "in", "is", "it", "its", "of", "on", "or",
        "that", "the", "this", "to", "was", "we", "were", "will", "with",
        "our", "their", "these", "those", "which", "using", "based", "paper"
    };
}

void Tokenizer::replace_all(std::string& str, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.length(), to);
        pos += to.length();
    }
}

std::vector<std::string> Tokenizer::tokenize(const std::string& text) const {
    // 1. Lowercase copy
    std::string normalized;
    normalized.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        normalized.push_back(static_cast<char>(std::tolower(ch)));
    }

    // 2. Preserve CS-specific tokens before stripping punctuation
    replace_all(normalized, "c++", " cpp ");
    replace_all(normalized, "c#", " csharp ");
    replace_all(normalized, "node.js", " nodejs ");
    replace_all(normalized, "tcp/ip", " tcpip ");
    replace_all(normalized, "b+tree", " bplustree ");
    replace_all(normalized, "b+-tree", " bplustree ");

    // 3. Split on non-alphanumeric characters and filter stop-words
    std::vector<std::string> tokens;
    std::string current;

    for (size_t i = 0; i < normalized.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(normalized[i]);
        if (std::isalnum(ch)) {
            current.push_back(static_cast<char>(ch));
        } else if (!current.empty()) {
            if (current.size() >= 2 && stop_words_.find(current) == stop_words_.end()) {
                tokens.push_back(current);
            }
            current.clear();
        }
    }

    if (!current.empty() && current.size() >= 2 &&
        stop_words_.find(current) == stop_words_.end()) {
        tokens.push_back(current);
    }

    return tokens;
}

}  // namespace csseek
