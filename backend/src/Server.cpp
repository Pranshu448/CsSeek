// backend/src/Server.cpp
#include "csseek/Server.hpp"

#include <iostream>

#include "httplib.h"
#include "json.hpp"

namespace csseek {

using json = nlohmann::json;

Server::Server(SearchEngine& engine) : engine_(engine) {}

int Server::parse_int(const std::string& value, int fallback) {
    try {
        return std::stoi(value);
    } catch (const std::exception&) {
        return fallback;
    }
}

void Server::start(const std::string& host, int port) {
    httplib::Server svr;

    // Allow React frontend (localhost / Vercel) to call the API
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    svr.Options(R"(.*)", [](const httplib::Request& /*req*/, httplib::Response& res) {
        res.status = 204;
    });

    svr.Get("/health", [](const httplib::Request& /*req*/, httplib::Response& res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    svr.Get("/api/search", [this](const httplib::Request& req, httplib::Response& res) {
        SearchQuery q;
        if (req.has_param("q")) q.raw_query = req.get_param_value("q");
        if (req.has_param("cat")) q.category = req.get_param_value("cat");
        if (req.has_param("k")) q.k = parse_int(req.get_param_value("k"), 10);
        if (req.has_param("page")) q.page = parse_int(req.get_param_value("page"), 1);

        SearchResponse resp = engine_.search(q);

        json results_json = json::array();
        for (size_t i = 0; i < resp.results.size(); ++i) {
            const auto& r = resp.results[i];
            results_json.push_back({
                {"doc_id", r.doc_id},
                {"arxiv_id", r.arxiv_id},
                {"arxiv_url", "https://arxiv.org/abs/" + r.arxiv_id},
                {"title", r.title},
                {"category", r.category},
                {"snippet", r.snippet},
                {"score", r.score}
            });
        }

        json payload = {
            {"query", q.raw_query},
            {"category", q.category},
            {"latency_ms", resp.latency_ms},
            {"cache_hit", resp.cache_hit},
            {"did_you_mean", resp.did_you_mean},
            {"total_hits", resp.total_hits},
            {"results", results_json}
        };

        res.set_content(payload.dump(), "application/json");
    });

    svr.Get("/api/autocomplete", [this](const httplib::Request& req, httplib::Response& res) {
        std::string prefix = req.has_param("q") ? req.get_param_value("q") : "";
        int limit = req.has_param("limit") ? parse_int(req.get_param_value("limit"), 5) : 5;

        auto suggestions = engine_.autocomplete(prefix, limit);
        json payload = {
            {"prefix", prefix},
            {"suggestions", suggestions}
        };

        res.set_content(payload.dump(), "application/json");
    });

    svr.Get("/api/stats", [this](const httplib::Request& /*req*/, httplib::Response& res) {
        EngineStats s = engine_.stats();
        uint64_t total_lookups = s.cache_hits + s.cache_misses;
        double hit_rate = (total_lookups > 0)
            ? (100.0 * static_cast<double>(s.cache_hits) / static_cast<double>(total_lookups))
            : 0.0;

        json payload = {
            {"total_docs", s.total_docs},
            {"vocab_size", s.vocab_size},
            {"trie_nodes", s.trie_nodes},
            {"load_time_ms", s.load_time_ms},
            {"index_time_ms", s.index_time_ms},
            {"aux_build_time_ms", s.aux_build_time_ms},
            {"cache_size", s.cache_size},
            {"cache_hits", s.cache_hits},
            {"cache_misses", s.cache_misses},
            {"cache_hit_rate_pct", hit_rate}
        };

        res.set_content(payload.dump(), "application/json");
    });

    std::cout << "CSSeek HTTP server listening on http://" << host << ":" << port << "\n";
    svr.listen(host, port);
}

}  // namespace csseek
