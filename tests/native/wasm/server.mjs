// [Documentation](../../../docs/pascal/program-structure/compiler/web.md)

import {createServer} from 'node:http';
import {readFileSync,readdirSync} from 'node:fs';

// Serve one SDK and the requested test files from memory. Match only exact
// names, so temporary input files and assistive logs stay outside the server.
export function testServer(fixtures) {
  const files = new Map([
    ...readdirSync(new URL('widgets/',import.meta.url)).filter(name => /^[a-z-]+\.mjs$/.test(name))
      .map(name => 'widgets/'+name),
    'host.mjs', 'avatar.mjs', 'files.mjs', 'file-access.mjs', 'file-save.mjs', 'worker.mjs',
    'transfer.mjs', 'jobs.mjs', 'webgl.mjs', 'shaders.mjs', 'core.mjs', 'numbers.mjs', 'input.mjs',
    'cui-wasm32.wasm', ...fixtures
  ].map(name => ['/' + name, readFileSync(new URL(name, import.meta.url))]));
  files.set('/portable.mjs', "Object.defineProperty(WebAssembly,'Suspending',{value:undefined});\n" +
    files.get('/worker.mjs'));
  return createServer((req, res) => {
    if (req.url === '/') {
      res.setHeader('content-type', 'text/html');
      res.end('<!doctype html><style>body{margin:0}canvas{display:block;width:100vw;height:100vh}</style><canvas></canvas>');
    } else if (files.has(req.url)) {
      res.setHeader('content-type', req.url.endsWith('.wasm') ? 'application/wasm' : 'text/javascript');
      res.end(files.get(req.url));
    } else {
      res.writeHead(404);
      res.end();
    }
  });
}
