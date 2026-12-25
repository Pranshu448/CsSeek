import { useCallback, useEffect, useState } from 'react';
import ResultCard from './components/ResultCard';
import SearchBar from './components/SearchBar';
import StatsBar from './components/StatsBar';
import './App.css';

const API_BASE = import.meta.env.VITE_API_URL || 'http://localhost:8080';

const SAMPLE_QUERIES = [
  'dijkstra shortest path',
  'b+tree indexing',
  'distributed consensus',
  'dijktra algoritm',
];

export default function App() {
  const [query, setQuery] = useState('');
  const [activeQuery, setActiveQuery] = useState('');
  const [k, setK] = useState(10);
  const [page, setPage] = useState(1);

  const [results, setResults] = useState([]);
  const [searchMeta, setSearchMeta] = useState(null);
  const [didYouMean, setDidYouMean] = useState('');
  const [engineStats, setEngineStats] = useState(null);

  const [loading, setLoading] = useState(false);
  const [error, setError] = useState('');

  const fetchStats = useCallback(async () => {
    try {
      const res = await fetch(`${API_BASE}/api/stats`);
      if (res.ok) {
        setEngineStats(await res.json());
      }
    } catch {
      // Backend might still be starting up
    }
  }, []);

  useEffect(() => {
    fetchStats();
  }, [fetchStats]);

  const executeSearch = useCallback(
    async (qText, topK = k, pageNum = 1) => {
      const trimmed = qText.trim();
      if (!trimmed) return;

      setLoading(true);
      setError('');

      try {
        const params = new URLSearchParams({
          q: trimmed,
          k: String(topK),
          page: String(pageNum),
        });

        const res = await fetch(`${API_BASE}/api/search?${params.toString()}`);
        if (!res.ok) throw new Error(`HTTP ${res.status}`);

        const data = await res.json();
        setActiveQuery(trimmed);
        setResults(data.results || []);
        setDidYouMean(data.did_you_mean || '');
        setSearchMeta({
          total_hits: data.total_hits || 0,
          latency_ms: data.latency_ms || 0,
          cache_hit: Boolean(data.cache_hit),
        });
        setPage(pageNum);
        fetchStats();
      } catch {
        setError(
          'Could not reach CSSeek C++ backend. Make sure csseek_server is running on port 8080.'
        );
      } finally {
        setLoading(false);
      }
    },
    [k, fetchStats]
  );

  const handleKChange = (newK) => {
    setK(newK);
    if (activeQuery) {
      executeSearch(activeQuery, newK, 1);
    }
  };

  const totalPages = searchMeta
    ? Math.max(1, Math.ceil(searchMeta.total_hits / k))
    : 1;

  return (
    <div className="app">
      <header className="header">
        <div className="brand">
          <h1>
            CS<span>Seek</span>
          </h1>
          <p>In-Memory C++17 Full-Text Search Engine for Computer Science</p>
        </div>

        <SearchBar
          apiBase={API_BASE}
          query={query}
          setQuery={setQuery}
          onSearch={(qText) => executeSearch(qText, k, 1)}
          loading={loading}
        />
      </header>

      <main className="main">
        <StatsBar engineStats={engineStats} searchMeta={searchMeta} />

        {error && <div className="error-banner">{error}</div>}

        {didYouMean && (
          <div className="dym-banner">
            Did you mean:{' '}
            <button
              type="button"
              className="dym-btn"
              onClick={() => {
                setQuery(didYouMean);
                executeSearch(didYouMean, k, 1);
              }}
            >
              {didYouMean}
            </button>
            ?
          </div>
        )}

        {!activeQuery && !loading && (
          <div className="empty-state">
            <p>Try a sample CS query:</p>
            <div className="sample-chips">
              {SAMPLE_QUERIES.map((sample) => (
                <button
                  key={sample}
                  type="button"
                  className="sample-chip"
                  onClick={() => {
                    setQuery(sample);
                    executeSearch(sample, k, 1);
                  }}
                >
                  {sample}
                </button>
              ))}
            </div>
          </div>
        )}

        {activeQuery && results.length > 0 && (
          <div className="controls-row">
            <span className="showing-label">
              Results for <strong>"{activeQuery}"</strong>
            </span>

            <label className="topk-select">
              Per page:
              <select
                value={k}
                onChange={(e) => handleKChange(Number(e.target.value))}
              >
                <option value={10}>10</option>
                <option value={20}>20</option>
                <option value={50}>50</option>
              </select>
            </label>
          </div>
        )}

        <div className="results-list">
          {results.map((r) => (
            <ResultCard key={r.doc_id} result={r} query={activeQuery} />
          ))}
        </div>

        {activeQuery && !loading && results.length === 0 && !error && (
          <div className="no-results">
            No matching papers found for <strong>"{activeQuery}"</strong>.
          </div>
        )}

        {searchMeta && searchMeta.total_hits > k && (
          <div className="pagination">
            <button
              type="button"
              disabled={page <= 1 || loading}
              onClick={() => executeSearch(activeQuery, k, page - 1)}
            >
              ← Previous
            </button>
            <span>
              Page <strong>{page}</strong> of {totalPages}
            </span>
            <button
              type="button"
              disabled={page >= totalPages || loading}
              onClick={() => executeSearch(activeQuery, k, page + 1)}
            >
              Next →
            </button>
          </div>
        )}
      </main>
    </div>
  );
}
