// backend/include/csseek/SnippetGenerator.hpp
#pragma once

#include <string>
#include <vector>

namespace csseek {

class SnippetGenerator {
public:
    std::string generate(const std::string& text,
                         const std::vector<std::string>& query_tokens,
                         size_t max_len = 220) const;
};

}  // namespace csseek
