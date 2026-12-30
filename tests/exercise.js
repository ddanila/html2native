;(() => {
  const get = id => document.getElementById(id);
  let phase = 'ready', live = [], idx = 0;
  setInterval(() => {
    try {
      const status = get('status').textContent;
      const result = get('outcome').textContent;
      if (phase === 'ready' && status.includes('Paused')) {
        get('start').click();
        phase = 'divide';
      }
      if (phase === 'divide' && status.includes('Halt')) {
        document.title = 'division ' + get('paper').textContent.trim() + ' ' + status;
        get('software').open = true;
        phase = 'catalog';
        return;
      }
      if (phase === 'catalog' && get('jobs').options.length) {
        live = Array.from(get('jobs').options).filter(o => o.text.startsWith('▶')).map(o => o.value);
        document.title = 'catalog ' + live.length;
        phase = 'choose';
        return;
      }
      if (phase === 'choose') {
        if (idx >= live.length) {
          document.title = 'done ' + idx;
          phase = 'done';
          return;
        }
        get('jobs').value = live[idx];
        get('jobs').dispatchEvent(new Event('change'));
        phase = 'load';
        return;
      }
      if (phase === 'load' && !get('playJob').disabled) {
        get('playJob').click();
        phase = 'check';
        return;
      }
      if (phase === 'check' && result.includes('Matched native C')) {
        document.title = live[idx++] + ' ' + result;
        phase = 'choose';
        return;
      }
      if (phase !== 'done')
        document.title = phase + ' ' + status + ' ' + get('error').textContent + ' ' + result;
    } catch (e) { document.title = 'caught ' + e; }
  }, 250);
})();
