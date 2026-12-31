// Exporta a animação em MP4 (quadro a quadro, sem perder frame).
// Uso (na pasta art-assets/07-codigo/animacao):  node render.cjs [prog] [formato] [segundos] [fps]
//   node render.cjs rnb-romantico-4 16x9 12 30   ->  saida/rnb-romantico-4-16x9.mp4
// Precisa de Node + Playwright (npm i playwright) e ffmpeg no PATH.
const { chromium } = require('playwright');
const { spawn } = require('child_process');
const path = require('path'), fs = require('fs');
const [prog = 'rnb-romantico-4', formato = '16x9', dur = '12', fps = '30'] = process.argv.slice(2);
const size = { '16x9': [1920, 1080], '9x16': [1080, 1920], '1x1': [1080, 1080] }[formato];
(async () => {
  fs.mkdirSync(path.join(__dirname, 'saida'), { recursive: true });
  const out = path.join(__dirname, 'saida', `${prog}-${formato}.mp4`);
  const browser = await chromium.launch({ args: ['--allow-file-access-from-files'] });
  const page = await browser.newPage({ viewport: { width: size[0], height: size[1] } });
  await page.goto('file://' + path.join(__dirname, 'animacao-gerar.html') + `?prog=${prog}&formato=${formato}&auto=0&dur=${dur}`);
  await page.waitForFunction('window.ready === true');
  await page.evaluate(() => document.fonts.ready);
  const ff = spawn('ffmpeg', ['-y', '-f', 'image2pipe', '-framerate', fps, '-i', '-', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '16', out], { stdio: ['pipe', 'ignore', 'inherit'] });
  const frames = Math.round(+dur * +fps);
  for (let f = 0; f < frames; f++) {
    await page.evaluate(t => window.render(t), f / +fps);
    ff.stdin.write(await page.screenshot({ type: 'png' }));
  }
  ff.stdin.end(); await new Promise(r => ff.on('close', r)); await browser.close();
  console.log('ok', out);
})();
