function highlightSnippet(snippet, rawQuery) {
    if (!snippet || !rawQuery) return snippet;
  
    const terms = rawQuery
      .toLowerCase()
      .split(/\s+/)
      .map((t) => t.replace(/[^a-z0-9]/g, ''))
      .filter((t) => t.length >= 2);
  
    if (terms.length === 0) return snippet;
  
    const uniqueTerms = Array.from(new Set(terms));
    const pattern = new RegExp(`(${uniqueTerms.join('|')})`, 'gi');
    const parts = snippet.split(pattern);
  
    return parts.map((part, idx) =>
      uniqueTerms.includes(part.toLowerCase()) ? (
        <mark key={idx} className="hl">
          {part}
        </mark>
      ) : (
        part
      )
    );
  }
  
  export default function ResultCard({ result, query }) {
    const pdfUrl = `https://arxiv.org/pdf/${result.arxiv_id}`;
  
    return (
      <article className="result-card">
        <div className="result-meta">
          <span className="cat-badge">{result.category}</span>
          <span className="arxiv-id">arXiv:{result.arxiv_id}</span>
          <span className="score-badge">BM25: {result.score.toFixed(2)}</span>
        </div>
  
        <h3 className="result-title">
          <a href={result.arxiv_url} target="_blank" rel="noreferrer">
            {result.title}
          </a>
        </h3>
  
        <p className="result-snippet">
          {highlightSnippet(result.snippet, query)}
        </p>
  
        <div className="result-links">
          <a href={result.arxiv_url} target="_blank" rel="noreferrer">
            Abstract ↗
          </a>
          <a href={pdfUrl} target="_blank" rel="noreferrer">
            PDF ↗
          </a>
        </div>
      </article>
    );
  }
  