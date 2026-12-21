import fs from 'node:fs';
import path from 'node:path';
import http from 'node:http';
import { spawn } from 'node:child_process';
import puppeteer from 'puppeteer-core';

const REPO_ROOT = process.cwd();

function parseArgs(argv) {
  const args = {
    scene: 'videos/how-electricity-works/index.html',
    out: 'videos/how-electricity-works/output/how_electricity_works_part1.mp4',
    duration: 20,
    fps: 30,
    width: 1080,
    height: 1920,
    workers: 4,
    keyframes: null, // comma-separated seconds for quick preview PNGs
    previewDir: 'preview',
    crf: 18,
    resume: false,
  };
  for (let i = 2; i < argv.length; i++) {
    const k = argv[i];
    const v = argv[i + 1];
    if (k === '--scene') { args.scene = v; i++; }
    else if (k === '--out') { args.out = v; i++; }
    else if (k === '--duration') { args.duration = Number(v); i++; }
    else if (k === '--fps') { args.fps = Number(v); i++; }
    else if (k === '--width') { args.width = Number(v); i++; }
    else if (k === '--height') { args.height = Number(v); i++; }
    else if (k === '--workers') { args.workers = Number(v); i++; }
    else if (k === '--keyframes') { args.keyframes = v.split(',').map(Number); i++; }
    else if (k === '--preview-dir') { args.previewDir = v; i++; }
    else if (k === '--crf') { args.crf = Number(v); i++; }
    else if (k === '--resume') { args.resume = true; }
  }
  return args;
}

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.mjs': 'application/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.woff2': 'font/woff2',
};

function startStaticServer(rootDir) {
  return new Promise((resolve) => {
    const server = http.createServer((req, res) => {
      const urlPath = decodeURIComponent((req.url || '/').split('?')[0]);
      if (urlPath === '/favicon.ico') {
        res.writeHead(204);
        res.end();
        return;
      }
      const fullPath = path.join(rootDir, urlPath);
      if (!fullPath.startsWith(rootDir) || !fs.existsSync(fullPath) || fs.statSync(fullPath).isDirectory()) {
        res.writeHead(404);
        res.end('Not found');
        return;
      }
      const ext = path.extname(fullPath).toLowerCase();
      res.writeHead(200, { 'Content-Type': MIME[ext] || 'application/octet-stream' });
      fs.createReadStream(fullPath).pipe(res);
    });
    server.listen(0, '127.0.0.1', () => {
      const { port } = server.address();
      resolve({ server, port });
    });
  });
}

async function launchBrowser() {
  return puppeteer.launch({
    executablePath: '/usr/bin/google-chrome',
    headless: 'new',
    args: [
      '--no-sandbox',
      '--disable-setuid-sandbox',
      '--disable-dev-shm-usage',
      '--use-gl=angle',
      '--use-angle=swiftshader',
      '--enable-unsafe-swiftshader',
      '--enable-webgl',
      '--ignore-gpu-blocklist',
      '--hide-scrollbars',
      '--mute-audio',
      '--font-render-hinting=none',
    ],
  });
}

async function encodeMp4(framesPattern, outPath, fps, crf) {
  fs.mkdirSync(path.dirname(outPath), { recursive: true });
  return new Promise((resolve, reject) => {
    const ff = spawn('ffmpeg', [
      '-y',
      '-framerate', String(fps),
      '-i', framesPattern,
      '-c:v', 'libx264',
      '-preset', 'medium',
      '-crf', String(crf),
      '-pix_fmt', 'yuv420p',
      '-movflags', '+faststart',
      '-r', String(fps),
      outPath,
    ], { stdio: ['ignore', 'pipe', 'pipe'] });

    let stderr = '';
    ff.stderr.on('data', (d) => { stderr += d.toString(); });
    ff.on('close', (code) => {
      if (code === 0) resolve();
      else reject(new Error(`ffmpeg exited with code ${code}:\n${stderr}`));
    });
  });
}

async function main() {
  const args = parseArgs(process.argv);
  const startTime = Date.now();
  const { server, port } = await startStaticServer(REPO_ROOT);
  const url = `http://127.0.0.1:${port}/${args.scene.replace(/^\/+/, '')}`;

  const browser = args.keyframes && args.keyframes.length > 0 ? await launchBrowser() : null;

  try {
    if (args.keyframes && args.keyframes.length > 0) {
      const previewDir = path.resolve(REPO_ROOT, args.previewDir);
      fs.mkdirSync(previewDir, { recursive: true });
      const page = await browser.newPage();
      await page.setViewport({ width: args.width, height: args.height, deviceScaleFactor: 1 });
      page.on('pageerror', (err) => console.error('[PAGE ERROR]', err));
      page.on('console', (msg) => {
        if (msg.type() === 'error') console.error('[CONSOLE ERROR]', msg.text());
      });
      await page.goto(url, { waitUntil: 'networkidle0' });
      await page.waitForFunction(() => typeof window.renderAtTime === 'function');

      for (const t of args.keyframes) {
        await page.evaluate((sec) => window.renderAtTime(sec), t);
        const filename = `frame_${String(t.toFixed(2)).replace('.', '_')}s.png`;
        const outFile = path.join(previewDir, filename);
        await page.screenshot({ path: outFile, type: 'png' });
        console.log(`Saved keyframe ${t}s -> ${outFile}`);
      }
      await page.close();
      console.log(`Done keyframes in ${((Date.now() - startTime) / 1000).toFixed(1)}s`);
      return;
    }

    const totalFrames = Math.round(args.duration * args.fps);
    const tmpDir = path.resolve(REPO_ROOT, 'tmp_frames');
    if (!args.resume) {
      fs.rmSync(tmpDir, { recursive: true, force: true });
    }
    fs.mkdirSync(tmpDir, { recursive: true });

    // Build exact list of remaining frames so work stays balanced across all workers even when resuming!
    const missingFrames = [];
    for (let f = 0; f < totalFrames; f++) {
      const framePath = path.join(tmpDir, `frame_${String(f).padStart(5, '0')}.jpg`);
      if (args.resume && fs.existsSync(framePath) && fs.statSync(framePath).size > 5000) {
        continue;
      }
      missingFrames.push(f);
    }

    const numWorkers = Math.max(1, Math.min(args.workers, Math.max(1, missingFrames.length)));
    console.log(`Rendering ${missingFrames.length}/${totalFrames} remaining frames (${args.width}x${args.height} @ ${args.fps}fps) using ${numWorkers} workers...`);

    let renderedNow = 0;
    const chunkSize = Math.ceil(missingFrames.length / numWorkers);

    const workerPromises = Array.from({ length: numWorkers }, async (_, workerIdx) => {
      const slice = missingFrames.slice(workerIdx * chunkSize, (workerIdx + 1) * chunkSize);
      if (slice.length === 0) return;

      const workerBrowser = await launchBrowser();
      try {
        const page = await workerBrowser.newPage();
        await page.setViewport({ width: args.width, height: args.height, deviceScaleFactor: 1 });
        page.on('pageerror', (err) => console.error(`[W${workerIdx} PAGE ERROR]`, err));
        await page.goto(url, { waitUntil: 'networkidle0' });
        await page.waitForFunction(() => typeof window.renderAtTime === 'function');

        const cdp = await page.createCDPSession();

        for (const f of slice) {
          const t = f / args.fps;
          await page.evaluate((sec) => window.renderAtTime(sec), t);
          const { data } = await cdp.send('Page.captureScreenshot', {
            format: 'jpeg',
            quality: 93,
            fromSurface: true,
            optimizeForSpeed: true,
          });
          const framePath = path.join(tmpDir, `frame_${String(f).padStart(5, '0')}.jpg`);
          fs.writeFileSync(framePath, Buffer.from(data, 'base64'));
          renderedNow++;
          if (renderedNow % 100 === 0 || renderedNow === missingFrames.length) {
            const elapsed = (Date.now() - startTime) / 1000;
            const rate = renderedNow / Math.max(elapsed, 0.01);
            const eta = (missingFrames.length - renderedNow) / Math.max(rate, 0.01);
            console.log(`Progress: ${renderedNow}/${missingFrames.length} new (${totalFrames - missingFrames.length + renderedNow}/${totalFrames} total) | ${rate.toFixed(1)} fps | ETA ${eta.toFixed(0)}s`);
          }
        }
        await cdp.detach();
        await page.close();
      } finally {
        await workerBrowser.close();
      }
    });

    await Promise.all(workerPromises);

    const renderSecs = (Date.now() - startTime) / 1000;
    console.log(`All ${totalFrames} frames rendered in ${renderSecs.toFixed(1)}s. Encoding MP4...`);

    const outPath = path.resolve(REPO_ROOT, args.out);
    await encodeMp4(path.join(tmpDir, 'frame_%05d.jpg'), outPath, args.fps, args.crf);

    fs.rmSync(tmpDir, { recursive: true, force: true });
    const totalSecs = (Date.now() - startTime) / 1000;
    const sizeMb = (fs.statSync(outPath).size / (1024 * 1024)).toFixed(2);
    console.log(`Encoded ${outPath} (${sizeMb} MB) in ${totalSecs.toFixed(1)}s total.`);
  } finally {
    if (browser) await browser.close();
    server.close();
  }
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
