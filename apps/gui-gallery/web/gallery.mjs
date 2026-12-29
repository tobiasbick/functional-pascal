// [Documentation](../README.md#browser)

const canvas = document.querySelector('canvas');
const status = document.querySelector('output');

function report(error) {
  status.textContent = error.message;
}

async function start() {
  try {
    const {mount} = await import('./host.mjs');
    const app = await mount(canvas, 'main.wasm', {
      browse: true,
      touchScroll: true,
      onFileError: report,
      onFiles: () => { status.textContent = ''; },
      onError: report
    });
    status.textContent = '';
    return app;
  } catch (error) {
    report(error);
  }
}

// The page owns this session until the SDK closes it on pagehide.
export const gallery = await start();
