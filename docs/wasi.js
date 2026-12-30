// The two compiled programs only write UTF-8 output and exit. Give each a fresh memory.
function runTrace(encoded) {
  const bytes = Uint8Array.from(atob(encoded), c => c.charCodeAt(0));
  const module = new WebAssembly.Module(bytes);
  const imports = WebAssembly.Module.imports(module).map(i => i.module + '.' + i.name);
  const output = [null, [], []];
  const exit = {};
  const instance = new WebAssembly.Instance(module, {wasi_snapshot_preview1: {
    fd_write(fd, ptr, count, written) {
      if (fd !== 1 && fd !== 2) return 8;
      const buffer = instance.exports.memory.buffer;
      const view = new DataView(buffer);
      let total = 0;
      for (let i = 0; i < count; i++) {
        const start = view.getUint32(ptr + 8*i, true);
        const size = view.getUint32(ptr + 8*i + 4, true);
        output[fd].push(...new Uint8Array(buffer, start, size));
        total += size;
      }
      view.setUint32(written, total, true);
      return 0;
    },
    proc_exit(code) {
      if (code !== 0) throw Error('WASI exit ' + code);
      throw exit;
    }
  }});
  try { instance.exports._start(); } catch (error) { if (error !== exit) throw error; }
  const decode = fd => new TextDecoder('utf-8', {fatal:true}).decode(Uint8Array.from(output[fd]));
  if (output[2].length) throw Error(decode(2));
  return {csv:decode(1), imports, size:bytes.length};
}

function comparePrograms(programs) {
  const panel = document.getElementById('wasm');
  for (const app of programs) {
    const details = document.createElement('details');
    const summary = document.createElement('summary');
    const trace = document.createElement('pre');
    details.append(summary, trace);
    panel.append(details);
    try {
      const result = runTrace(app.wasm);
      trace.textContent = result.csv + '\n' + result.imports.join('\n');
      if (result.csv !== app.native) throw Error('output differs from native');
      summary.textContent = app.name + ' · 8 ticks match native · ' + result.size + ' bytes';
      details.dataset.match = app.name;
    } catch (error) {
      summary.textContent = app.name + ' · ' + error.message;
      details.open = true;
    }
  }
}
