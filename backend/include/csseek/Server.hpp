// backend/include/csseek/Server.hpp
#pragma once

#include <string>

#include "csseek/SearchEngine.hpp"

namespace csseek {

class Server {
public:
    explicit Server(SearchEngine& engine);

    void start(const std::string& host, int port);

private:
    SearchEngine& engine_;

    static int parse_int(const std::string& value, int fallback);
};

}  // namespace csseek
