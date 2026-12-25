// backend/include/csseek/Tokenizer.hpp
#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace csseek {

class Tokenizer {
public:
    Tokenizer();

    std::vector<std::string> tokenize(const std::string& text) const;

private:
    std::unordered_set<std::string> stop_words_;

    static void replace_all(std::string& str, const std::string& from, const std::string& to);
};

}  // namespace csseek
