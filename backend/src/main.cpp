#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "csseek/BM25Ranker.hpp"
#include "csseek/SearchEngine.hpp"
#include "csseek/Server.hpp"

int main(int argc, char* argv[]) {
    
    std::cout << std::unitbuf;

    std::string corpus_path = (argc > 1) ? argv[1] : "../data/cs_corpus.jsonl";

    int port = 8080;
    if (const char* env_port = std::getenv("PORT")) {
        try {
            port = std::stoi(env_port);
        } catch (const std::exception&) {
            port = 8080;
        }
    }

    auto ranker = std::make_unique<csseek::BM25Ranker>();
    csseek::SearchEngine engine(std::move(ranker), 500);

    std::cout << "Initializing CSSeek from " << corpus_path << "...\n";
    if (!engine.init(corpus_path, 4)) {
        std::cerr << "Failed to initialize CSSeek engine.\n";
        return 1;
    }

    auto s = engine.stats();
    std::cout << "Ready! Docs: " << s.total_docs
              << " | Vocab: " << s.vocab_size
              << " | Load: " << s.load_time_ms << " ms"
              << " | Index(4T): " << s.index_time_ms << " ms"
              << " | Trie+BKTree: " << s.aux_build_time_ms << " ms\n";

    csseek::Server server(engine);
    server.start("0.0.0.0", port);

    return 0;
}
