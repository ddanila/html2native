;(() => {
  const get = id => document.getElementById(id);
  function select(id, value) {
    get(id).value = value;
    get(id).dispatchEvent(new Event('change'));
  }
  let stage = 0;
  setInterval(() => {
    try {
      const status = get('status').textContent;
      if (stage === 0 && !status.includes('Paused')) return;
      if (stage < 3) {
        const view = ['1957', 'book', '1959'][stage++];
        select('edition', view);
        document.title = view + ' heater=' + !!get('lamp-heater')
           + ' caption=' + !!document.querySelector('.book-caption');
      } else if (stage === 3) {
        get('blank').click();
        select('deck', 'roundtrip');
        stage++;
      } else if (stage === 4 && get('deckInfo').textContent.includes('Magnetic round trip')) {
        get('start').click();
        stage++;
      } else if (stage === 5 && status.includes('Halt')) {
        document.title = 'tape ' + get('drive').textContent + ' ' + get('paper').textContent.trim();
        stage++;
      } else if (stage === 6) {
        get('playFilm').click();
        stage++;
      } else if (stage === 7) {
        const text = get('programNow')?.textContent || '';
        document.title = 'film ' + status + ' ' + text;
        if (text.includes('Watch φ')) stage++;
      } else if (stage === 8) {
        document.title = 'done controls';
        stage++;
      } else document.title = stage + ' ' + status + ' ' + get('error').textContent;
    } catch (e) { document.title = 'caught ' + e; }
  }, 750);
})();
