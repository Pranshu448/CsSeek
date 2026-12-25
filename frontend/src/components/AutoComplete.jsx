export default function AutoComplete({
    suggestions,
    activeIndex,
    onSelect,
    onHover,
  }) {
    if (!suggestions || suggestions.length === 0) return null;
  
    return (
      <ul className="autocomplete-list" role="listbox">
        {suggestions.map((item, index) => (
          <li
            key={item}
            role="option"
            aria-selected={index === activeIndex}
            className={`autocomplete-item ${index === activeIndex ? 'active' : ''}`}
            onMouseEnter={() => onHover(index)}
            onMouseDown={(e) => {
              e.preventDefault(); // prevents input blur before click registers
              onSelect(item);
            }}
          >
            <span className="ac-icon">⌕</span>
            <span>{item}</span>
          </li>
        ))}
      </ul>
    );
  }
  