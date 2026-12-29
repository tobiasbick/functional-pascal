// [Documentation](../../../../docs/pascal/program-structure/compiler/web-widgets.md)

import assert from 'node:assert/strict';

// Native RGBA8 before input. Each pair uses scale one with motion and
// scale two with reduced motion. See Browser widgets for the viewport.
export const nativeFrames = {
  editors: [
    '4692698d6d0fbdbdcd5cdab5001cb757cdf480b8cf9ed3900ca5799f3e89af97',
    '3571136827ccddaeba0a5cbfda54452c51ca0a8d1ec4b7fcd85f2c48dfe70723'
  ],
  virtualedit: [
    '682d961e18e71851dbee653971921a5cdb55b410823e6b95ec8cc7ce45f1f18e',
    '3bf28af1f7b28d01d3446f18658b77f3268d6d6ae3757e06df59df2dbb3599ab'
  ],
  formfields: [
    '8685022e49559a90af26a956b699de679766bda87660208971dccaebb81295db',
    'db9b5035d292daaf9de05a6ff05559b65208bc17400f834bebf4e9279804e328'
  ],
  appointments: [
    '89766e1a4ef637a388ad71dfd0a39209f2f78d84636ff828dcf49dcfdbc9219b',
    'c6d58e4191e5c3e71af4ad88cd62de81541053d266eca0edebfe7b9eecff19bc'
  ],
  commands: [
    'e16745d8c3c030791c1916eb2bf40a1349fc5dd9dfd816eacba3658526e6ef03',
    'cf6529c9e3b999d5d3f0835893d88929491923cfa6cf70d7c1cef20dfdaa9e01'
  ],
  details: [
    '488d2c8e9404074684f55f85b702e8df8b1f1f293467687a3c2d2ce2315f32b5',
    'e06e56e22855cef642ec624ce775e9764ac47fe3564ae046b43660f1361ad254'
  ],
  reader: [
    'a3b77cf82b2a0e3ca3b94616732f20c059ef9954572914c198a6be2b621480f3',
    'b3304986e7aa117cb6188faed686a7203b5c62cb38222dcfb1a725356f3a28dc'
  ],
  specialized: [
    'b61bb73790a0ae008e3ec2604ea17b576f8c741ed1df9f8b7c841c392c4ad7eb',
    '0d29c74cb979d397e359b0d99e91664bc4bba8b4ee10542a3cc699d8a026e463'
  ],
  guides: [
    '3403bd10fe715b31d6259e82ec7ce4f8ea34e665b54e263c85a1c87c72b29634',
    '150e1fe3342bbf94bf61ca1ed6bb4d48d4f737d0a60c4313863a7b88d33397ce'
  ],
  plots: [
    'bfc70f3f9c67439e2f5350e0a2eb48a01fbbcdfd793e49170ec705350aa819d3',
    '8f3acde2f3fc0860b4b5471b23582e7f765665b6d879551ab7eb4d18e7baa26a'
  ],
  schedule: [
    'ff0900edbddcafbc7837dfcc62d1fcdd8698748f0a117220a015fefb52659bd7',
    'bd946f4d5775c84a11e6b206de08391776105aed3f0e66220faa7e524bdb5d71'
  ],
  devtools: [
    'bca6e0c6963807be03a5b2755f70fdfadd6dad536ef5add6e63b3d1951c59b08',
    '4cf663e9984fb1f7d6a4c1d85dd5dce53a49cf9739fcdeb1c5b28686596bba97'
  ],
  inspection: [
    'e61bcfc0cb22b70146c19dbec146548a1393a312c0fbf76097d4e81d50ea741c',
    '475aad7f9e4203d27cb7657493cc97f888b4fc58619b74bf9c3cf0a73e36dc31'
  ],
  workbench: [
    '094cfdd6f0f757bfc66905e00c99e342e86f25968b2ad636fc627fd3c0b8b389',
    '2f1aa7bddd010aa790a43951593a8b1f5e49c065f49edceb2cdf2fe32e37255f'
  ],
  filesystem: [
    '3baf5be5792f75bf9f6d4d48b69be0b8f64cc86b19a1a6bf0c19a5d96b17c994',
    '8558ef8006bca4ce8f98fc2b1bd860639151bb9cc430951c4c46416912406205'
  ],
  sharing: [
    '139e27dfba404867e074c0995c1d1f934e56c6616e5e92491bc2da6b064702fc',
    '50d38da4125fb4750f2726f6c036db8ac2ecf46d4ddffd96dbd29e5869b33b33'
  ],
  drawingtools: [
    '640f76f8d105e3d26459c45445da014e50864086355b2c2fab92be4a8d7d713b',
    '20f6ce42a343ede742e3e2954c23b8ee0287328c6bfb04aefb9fc1be93035e5b'
  ]
};

// Return the RGBA8 hash of frame or the visible canvas. Run in the page.
export async function digest(frame) {
  const c = frame || document.querySelector('canvas');
  const rgba = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
  const bytes = await crypto.subtle.digest('SHA-256', rgba);
  return Array.from(new Uint8Array(bytes), x => x.toString(16).padStart(2, '0')).join('');
}

// Save a software reference or check WebGL2 at the same scale. Use the
// optional frozen canvas for animated controls. Verify expected hashes for
// each fixed scene before using its software image as a reference.
export async function compare(page, reference, expected, frame) {
  if (!reference) {
    if (expected) assert.equal(await page.evaluate(digest,frame), expected);
    return page.evaluate(frozen => (frozen || document.querySelector('canvas')).toDataURL(),frame);
  }
  const metrics = await page.evaluate(async ([url,frozen]) => {
    const source = new Image();
    source.src = url;
    await source.decode();
    const c = frozen || document.querySelector('canvas');
    if (c.width !== source.width || c.height !== source.height) throw Error('Different canvas dimensions');
    const target = document.createElement('canvas');
    target.width = c.width;
    target.height = c.height;
    const ctx = target.getContext('2d');
    ctx.drawImage(source, 0, 0);
    const a = ctx.getImageData(0, 0, c.width, c.height).data;
    const b = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
    let peak = 0, sum = 0, changed = 0;
    for (let i = 0; i < a.length; i++) {
      const diff = Math.abs(a[i] - b[i]);
      if (diff > 3) changed++;
      peak = Math.max(peak, diff);
      sum += diff;
    }
    return {peak, changed, mean:sum / a.length};
  }, [reference,frame]);
  assert(metrics.peak <= 16 && metrics.mean <= 0.01, JSON.stringify(metrics));
}
