// [Documentation](../../../docs/pascal/program-structure/compiler/web-assistive.md)

import {execFileSync} from 'node:child_process';
import {homedir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';

// Start a private desktop. Bind no user device, display, speech socket or
// D-Bus session. The kernel discards all output files with this namespace.
if (process.platform !== 'linux') throw Error('The Orca test requires a Linux desktop stack');
const width = process.argv[2] ?? '64';
if (!['40','64'].includes(width) || process.argv.length > 3) throw Error('Usage: node assistive.mjs [40|64]');
const cache = process.env.XDG_CACHE_HOME || join(homedir(),'.cache');
const env = {
  HOME:'/tmp/home', XDG_CONFIG_HOME:'/tmp/home/.config', XDG_CACHE_HOME:'/tmp/cache',
  XDG_RUNTIME_DIR:'/tmp/run', XDG_SESSION_TYPE:'x11', WINDOWPATH:'1', LC_ALL:'C.UTF-8',
  GSETTINGS_BACKEND:'keyfile', GTK_A11Y:'atspi', GDK_BACKEND:'x11', NO_AT_BRIDGE:'0',
  BRLAPI_HOST:':0', SPEECHD_ADDRESS:'unix_socket:/tmp/run/speech.sock',
  ALSA_CONFIG_PATH:'/tmp/alsa.conf',
  PLAYWRIGHT_BROWSERS_PATH:process.env.PLAYWRIGHT_BROWSERS_PATH || join(cache,'ms-playwright')
};
for (const name of ['PATH','PLAYWRIGHT_HOST_PLATFORM_OVERRIDE','GI_TYPELIB_PATH','GSETTINGS_SCHEMA_DIR',
  'LD_LIBRARY_PATH','PYTHONPATH']) {
  if (process.env[name]) env[name] = process.env[name];
}
execFileSync('bwrap',[
  '--die-with-parent','--unshare-user','--unshare-net','--unshare-pid','--unshare-ipc',
  '--ro-bind','/','/','--dev','/dev','--proc','/proc','--tmpfs','/tmp','--tmpfs','/run',
  '--tmpfs','/var/lib','--dir','/var/lib/BrlAPI','--dir','/tmp/home','--dir','/tmp/run',
  '--chdir','/tmp','xvfb-run','-a','-s','-screen 0 1360x1200x24','dbus-run-session','--',
  process.execPath,fileURLToPath(new URL('./assistive/trace.mjs',import.meta.url)),width
],{env,stdio:'inherit',timeout:150000});
