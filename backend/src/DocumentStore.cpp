// backend/src/DocumentStore.cpp
#include "csseek/DocumentStore.hpp"

#include <fstream>
#include <iostream>

#include "json.hpp"

namespace csseek {

bool DocumentStore::load_jsonl(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open corpus file: " << filepath << "\n";
        return false;
    }

    docs_.clear();
    docs_.reserve(20000);

    std::string line;
    uint32_t next_id = 0;
    size_t skipped = 0;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        try {
            nlohmann::json obj = nlohmann::json::parse(line);
            Document doc;
            doc.doc_id = next_id++;
            doc.arxiv_id = obj.value("id", "");
            doc.title = obj.value("title", "");
            doc.abstract_text = obj.value("abstract", "");
            doc.category = obj.value("cat", "");
            docs_.push_back(std::move(doc));
        } catch (const std::exception&) {
            ++skipped;
        }
    }

    if (skipped > 0) {
        std::cerr << "Warning: Skipped " << skipped << " malformed lines.\n";
    }
    return !docs_.empty();
}

}  // namespace csseek
