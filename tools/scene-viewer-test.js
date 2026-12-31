// Included only in the temporary Chromium test page.
async function verifyScenes(a, b) {
  function check(condition, message) {
    if (!condition) throw Error(message);
  }
  async function choose(id, contents) {
    // Keep File.text() on the microtask queue. Chromium's --dump-dom can finish
    // before native file I/O, even with a virtual time budget.
    const file = new File([contents], id + '.jsonl');
    file.text = async () => contents;
    await el(id).onchange({target: {files: [file]}});
  }
  function scrubTo(i) {
    el('scrub').value = i;
    el('scrub').dispatchEvent(new Event('input'));
  }
  const cells = () => Array.from(el('delta').querySelectorAll('td'), td => td.textContent);
  const verdict = () => el('verdict').textContent;
  try {
    el('sample').click();
    check(verdict() === 'First difference at tick 6 · #3 Scout · vx', 'Unexpected sample divergence');
    check(cells().join('|') === '#3 Scout|vx|2|4', 'Wrong velocity comparison');
    scrubTo(5);
    check(el('delta').hidden && el('frame').textContent.includes('All fields match'), 'Tick 5');
    scrubTo(7);
    check(cells().join('|') === '#3 Scout|x|-106|-104|#3 Scout|vx|2|4', 'Tick 7');
    el('first').click();
    check(el('scrub').value === '6', 'Jump to first difference');
    await choose('candidate', a.replaceAll('\n', '\r\n'));
    check(verdict() === 'Matching traces · 13 frames' && el('first').hidden, 'Equal files');
    const lines = a.trimEnd().split('\n');
    await choose('candidate', lines.slice(0, -1).join('\n'));
    check(cells().join('|') === 'Scene|tick|12|Missing', 'Missing frame');
    await choose('candidate', b.replace('Scout', '<em>'));
    check(cells()[3] === '<em>' && !el('delta').querySelector('em'), 'Node text');
    for (const bad of [a.replace('"tick":1,', '"tick":2,'), a.replace('"parent":-1', '"parent":0'),
                       a.replace('beacon.obj', 'aux.obj'), a.replace('Scout', 'West'), '{', '']) {
      await choose('candidate', bad);
      check(el('review').hidden && el('name1').className === 'bad', 'Invalid input accepted');
    }
    const nearMax = tick => lines[0].replace('"tick":0', '"tick":' + tick);
    await choose('baseline', nearMax('18446744073709551613'));
    await choose('candidate', nearMax('18446744073709551614'));
    check(cells().join('|') === 'Scene|tick|18446744073709551613|18446744073709551614', 'Tick precision');
    await choose('candidate', nearMax('18446744073709551615'));
    check(el('review').hidden, 'Reserved tick accepted');
    const pending = choose('candidate', b);
    el('reset').click();
    await pending;
    check(el('review').hidden && !verdict() && el('name1').textContent === 'No comparison loaded'
      && el('step').textContent === 'Tick 4 of 8', 'Reset during a pending load');
    document.body.dataset.sceneCheck = 'pass';
  } catch (error) {
    el('verdict').textContent = error.message + ' / ' + verdict();
  }
}
