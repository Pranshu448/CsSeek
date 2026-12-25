# CSSeek

Search the titles and abstracts of **20,000 arXiv computer science papers** with an in-memory C++17 engine and a React interface. CSSeek builds its index at startup from the bundled corpus. It needs no database or external search service.

[Quick start](#quick-start) · [API](#api) · [How search works](#how-search-works) · [Benchmarks](#benchmarks) · [Native build](#native-build)

| Indexed papers | Unique terms | Index build · 4 threads | Top-10 search · p95 |
| ---: | ---: | ---: | ---: |
| 20,000 | 42,153 | 123 ms | 0.272 ms |

Measured on an Apple M3. Search timing covers first-pass queries inside the engine and excludes HTTP and JSON serialization. [See the workload and results](#benchmarks).

## Quick start

You need Docker for the API. For the web interface, use npm and Node.js 20.19+ on the 20.x line or 22.12+. A [native C++ build](#native-build) is also available.

### 1. Start the API

```bash
git clone https://github.com/Pranshu448/CsSeek.git
cd CsSeek
docker build -f backend/Dockerfile -t csseek .
docker run --rm -p 127.0.0.1:8080:8080 csseek
```

The image build runs the C++ tests and unpacks the [corpus](data/cs_corpus.jsonl.gz). Once the server starts, open [health](http://localhost:8080/health) or [index statistics](http://localhost:8080/api/stats).

### 2. Start the web interface

In a second terminal, run these commands from the repository root.

```bash
cd frontend
npm ci
npm run dev
```

Open [localhost:5173](http://localhost:5173) or the URL Vite prints. Try these queries with the bundled corpus.

| Try | What to look for |
| --- | --- |
| Type `graph neu` | Autocomplete keeps the first word and suggests `graph neural`. |
| Search for `dijktra algoritm` | The engine suggests `dijkstra algorithm` while preserving the original results. |
| Search for `distributed consensus` twice | The second request can reuse the cached results. |

## API

All four endpoints accept `GET` and return JSON. The default base URL is `http://localhost:8080`.

| Endpoint | Parameters | Returns |
| --- | --- | --- |
| [`/api/search`](http://localhost:8080/api/search?q=graph%20coloring&cat=cs.DS&k=1) | `q`, optional `cat`, `k` (1–50, default 10), `page` (starts at 1) | Ranked papers, snippets, arXiv links, total matches, spelling suggestion, latency and cache status |
| [`/api/autocomplete`](http://localhost:8080/api/autocomplete?q=graph%20neu&limit=3) | `q`, `limit` (default 5) | Completions for the last word, ranked by document frequency |
| [`/api/stats`](http://localhost:8080/api/stats) | None | Index size, build timings and cache counters |
| [`/health`](http://localhost:8080/health) | None | `{"status":"ok"}` |

### Search by category

```bash
curl -G http://localhost:8080/api/search \
  --data-urlencode 'q=graph coloring' \
  --data-urlencode 'cat=cs.DS' \
  --data-urlencode 'k=1'
```

This query finds **774 papers** in `cs.DS` that match at least one query term. The first result is [Data Reduction for Graph Coloring Problems](https://arxiv.org/abs/1104.4229). Here is an abbreviated first response.

```json
{
  "query": "graph coloring",
  "category": "cs.DS",
  "total_hits": 774,
  "cache_hit": false,
  "did_you_mean": "",
  "results": [
    {
      "title": "Data Reduction for Graph Coloring Problems",
      "arxiv_id": "1104.4229",
      "arxiv_url": "https://arxiv.org/abs/1104.4229",
      "category": "cs.DS"
    }
  ]
}
```

Repeat the request to see `cache_hit` change to `true`. Use `--data-urlencode` for queries such as `C++` and `B+Tree` so the server receives literal plus signs.

## How search works

```text
React UI
  └── C++ HTTP API
        ├── /api/autocomplete
        │     └── Prefix trie → Ranked completions
        │
        └── /api/search
              └── LRU cache
                    ├── Hit → Cached response
                    └── Miss → Tokenizer
                          ├── Rare terms → BK-tree → Suggestion
                          └── Original terms → Inverted index
                                └── BM25 → Top matches → Snippets
```

- **Indexing.** Four workers tokenize separate document ranges into private maps. The [index builder](backend/src/InvertedIndex.cpp) merges them in document order. This avoids a shared write lock during tokenization at the cost of temporary memory for the maps.
- **Tokenization.** The [tokenizer](backend/src/Tokenizer.cpp) normalizes terms such as `C++` → `cpp`, `C#` → `csharp` and `TCP/IP` → `tcpip` before splitting punctuation and filtering stop words.
- **Ranking.** [BM25](backend/src/BM25Ranker.cpp) weights title occurrences 2.5 times as heavily as abstract occurrences, with `k₁ = 1.5` and `b = 0.75`. A min-heap retains the best `page × k` candidates, so deeper pages require more work.
- **Suggestions.** A [trie](backend/src/Trie.cpp) stores 113,293 nodes in one vector. The [BK-tree](backend/src/BKTree.cpp) considers terms found in at least three documents and suggests alternatives within two edits. Ranking always uses the original query.
- **Caching.** The [engine](backend/src/SearchEngine.cpp) caches up to 500 responses by raw query, category, page size and page number. Searches with zero matches skip the cache. Restarting the process clears the cache and rebuilds the index.

## Benchmarks

### Native indexing and search

One native run on an Apple M3 with Apple Clang 17, C++17 and `-O3`, using all 20,000 papers. The [benchmark harness](backend/benchmarks/EngineBenchmark.cpp) times the inverted index separately from loading the corpus and building the suggestion structures.

| Index workers | Build time | Speedup |
| ---: | ---: | ---: |
| 1 | 382.0 ms | 1.00× |
| 2 | 222.7 ms | 1.72× |
| 4 (server default) | 123.0 ms | 3.11× |
| 8 | 99.7 ms | 3.83× |

| In-process operation | Samples | p50 | p95 | p99 |
| --- | ---: | ---: | ---: | ---: |
| Top-10 search, first pass | 30 | 0.128 ms | 0.272 ms | 0.275 ms |
| Top-10 search, repeated | 300 | 0.001 ms | 0.001 ms | 0.001 ms |
| Autocomplete, five suggestions | 500 | 0.003 ms | 0.014 ms | 0.015 ms |

The harness runs 30 distinct queries, repeats them ten times, then tests ten prefixes over 50 rounds. The small first-pass sample makes its upper percentiles sensitive to individual queries. These measurements exclude network overhead and concurrent traffic.

### Concurrent HTTP load test (`oha`)

**1,749,864 completed requests across six trials.** Every measured request returned HTTP 200. No client errors or deadline aborts were recorded.

| Workload | Total HTTP 200 | Median req/s | Cache hits | p50 (ms) | p95 (ms) | p99 (ms) | p99.9 (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Mixed | 805,543 | **18,156** | 83.35% | 1.43 | 4.20 | 22.63 | 140.57 |
| Hot cache | 944,321 | **21,390** | 100.00% | 1.26 | 3.29 | 21.42 | 123.36 |

- **Mixed** draws from 600 ordered pairs of 25 distinct terms, exceeding the 500-entry cache.
- **Hot cache** repeats `dijkstra shortest path` after warm-up.

Each workload ran three times with `oha` 1.17.0, 50 concurrent HTTP connections and `k=10`. Each trial used a fresh Linux container on Docker Desktop on an Apple M3, with a 3-second warm-up followed by 15 seconds of load. The client ran on the same Mac over loopback. The `-w` flag lets outstanding requests finish.

Throughput and each latency percentile are medians of the three trial values. Cache hit rates use the combined changes in `/api/stats` counters across measured intervals. Each trial’s hits plus misses matched its HTTP 200 count. [View individual trials](backend/benchmarks/http_results.csv).

<details>
<summary>Reproduce the HTTP benchmark</summary>

Run from the repository root with Docker, Python 3 and `oha` 1.17.0 installed. The [benchmark script](backend/benchmarks/http_benchmark.py) chooses temporary loopback ports and prints one JSON record per trial.

```bash
docker build -f backend/Dockerfile -t csseek:oha-bench .
python3 backend/benchmarks/http_benchmark.py
```

</details>

## Native build

Use CMake 3.16+, a C++17 compiler and gzip. The repository includes [cpp-httplib and nlohmann/json](backend/third_party). From the repository root, run the following commands.

```bash
gunzip -k data/cs_corpus.jsonl.gz  # Skip if the JSONL file already exists
cmake -S backend -B backend/build
cmake --build backend/build --parallel
./backend/build/csseek_server data/cs_corpus.jsonl
```

### Tests and benchmarks

After the native build, run the [unit tests](backend/tests/UnitTests.cpp) and reproduce the benchmark tables from the repository root.

```bash
(cd backend/build && ctest --output-on-failure)
./backend/build/csseek_bench data/cs_corpus.jsonl
```

## Deployment

| Service | Build settings | Configuration |
| --- | --- | --- |
| C++ API | Use [backend/Dockerfile](backend/Dockerfile) with the repository root as the build context so Docker can read `data/`. | The server reads `PORT` at runtime and defaults to `8080`. |
| React UI | From [frontend/](frontend), run `npm ci && npm run build` and serve `dist/`. | Set `VITE_API_URL` before building to the API origin, such as `https://api.example.com`, without a trailing slash or `/api`. |
