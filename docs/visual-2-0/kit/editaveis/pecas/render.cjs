const { chromium } = require('playwright'); const fs = require('fs');
const out = 'Chord Code 2.0 - Kit Visual/05 Pecas prontas'; const bgo = 'Chord Code 2.0 - Kit Visual/06 Fundos';
fs.mkdirSync(out, { recursive: true }); fs.mkdirSync(bgo, { recursive: true });
const jobs = [
  ['bg', 1920, 1080, bgo + '/fundo-1920x1080.png'], ['bg', 1080, 1920, bgo + '/fundo-story-1080x1920.png'],
  ['bg', 1080, 1350, bgo + '/fundo-feed-1080x1350.png'], ['bg', 1080, 1080, bgo + '/fundo-quadrado-1080x1080.png'],
  ['bg-lado', 1920, 1080, bgo + '/fundo-brilho-lateral-1920x1080.png'], ['bg', 2560, 1440, bgo + '/fundo-2560x1440.png'],
  ['post', 1080, 1350, out + '/post-feed-1080x1350.png'], ['story', 1080, 1920, out + '/story-1080x1920.png'],
  ['banner', 1920, 1080, out + '/banner-1920x1080.png'], ['thumb', 1280, 720, out + '/thumbnail-youtube-1280x720.png'],
  ['fx', 1920, 1080, out + '/anuncio-fx-1920x1080.png'],
];
(async () => {
  const b = await chromium.launch(); const p = await b.newPage({ deviceScaleFactor: 1 });
  for (const [k, w, h, f] of jobs) {
    await p.setViewportSize({ width: w, height: h });
    await p.goto(`file://${process.cwd()}/fonte/pecas.html?k=${k}&w=${w}&h=${h}`); await p.waitForTimeout(400);
    await p.screenshot({ path: f, clip: { x: 0, y: 0, width: w, height: h } });
  }
  await b.close();
})();
