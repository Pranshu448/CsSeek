export default function StatsBar({ engineStats, searchMeta }) {
    return (
      <section className="stats-container">
        {engineStats && (
          <div className="engine-stats">
            <span>
              <strong>{engineStats.total_docs.toLocaleString()}</strong> CS Papers
            </span>
            <span className="dot">•</span>
            <span>
              <strong>{engineStats.vocab_size.toLocaleString()}</strong> Terms
            </span>
            <span className="dot">•</span>
            <span>
              Index (4T): <strong>{engineStats.index_time_ms.toFixed(1)} ms</strong>
            </span>
            <span className="dot">•</span>
            <span>
              Cache Hit Rate:{' '}
              <strong>{engineStats.cache_hit_rate_pct.toFixed(1)}%</strong>
            </span>
          </div>
        )}
  
        {searchMeta && (
          <div className="query-telemetry">
            <span>
              <strong>{searchMeta.total_hits.toLocaleString()}</strong> matches
            </span>
            <span className="dot">•</span>
            <span>
              Latency: <strong>{searchMeta.latency_ms.toFixed(3)} ms</strong>
            </span>
            {searchMeta.total_hits > 0 && (
            <span
              className={`cache-pill ${searchMeta.cache_hit ? 'hit' : 'miss'}`}
            >
              {searchMeta.cache_hit ? 'LRU CACHE HIT' : 'CACHE MISS'}
            </span>
          )}

          </div>
        )}
      </section>
    );
  }
  