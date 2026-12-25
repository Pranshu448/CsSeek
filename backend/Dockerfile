# Stage 1: Build C++17 binary & run unit tests
FROM gcc:13 AS builder

RUN apt-get update && \
    apt-get install -y --no-install-recommends cmake && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY backend/ ./backend/

# Bookworm's libstdc++ predates GCC 13.
RUN cmake -B backend/build -S backend -DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ && \
    cmake --build backend/build --target csseek_server csseek_tests -j$(nproc) && \
    ./backend/build/csseek_tests

# Stage 2: Minimal runtime image
FROM debian:bookworm-slim

WORKDIR /app

COPY --from=builder /src/backend/build/csseek_server ./csseek_server
COPY data/cs_corpus.jsonl.gz ./data/cs_corpus.jsonl.gz

RUN gunzip ./data/cs_corpus.jsonl.gz

EXPOSE 8080

CMD ["./csseek_server", "/app/data/cs_corpus.jsonl"]
