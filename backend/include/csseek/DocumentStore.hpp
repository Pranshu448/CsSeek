// backend/include/csseek/DocumentStore.hpp
#pragma once

#include <string>
#include <vector>

#include "csseek/Types.hpp"

namespace csseek {

class DocumentStore {
public:
    bool load_jsonl(const std::string& filepath);

    const Document& get(uint32_t doc_id) const { return docs_[doc_id]; }
    Document& get_mutable(uint32_t doc_id) { return docs_[doc_id]; }
    size_t size() const { return docs_.size(); }
    const std::vector<Document>& all() const { return docs_; }

private:
    std::vector<Document> docs_;
};

}  // namespace csseek
