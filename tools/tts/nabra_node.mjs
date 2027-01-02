#!/usr/bin/env node
import { createServer } from 'node:http';
import { createReadStream } from 'node:fs';
import { createHash } from 'node:crypto';
import { access, readFile, stat, writeFile, mkdir } from 'node:fs/promises';
import { pathToFileURL } from 'node:url';
import { dirname, join, resolve } from 'node:path';

const MODEL_SHA256 = 'cafb38ee0d39629c1e228fd7f120bb8dbec896342880f3ac8318cfc10e3f19ff';
const VOICE_SHA256 = '129d447a7c9bdce1d5b6cb5ecb789bbfd9f427b7775131a97dfa5638583b3b92';
const SAMPLE_RATE = 24000;

function readArgs(argv) {
  const result = {};
  for (let i = 0; i < argv.length; i++) {
    if (!argv[i].startsWith('--') || i + 1 >= argv.length) throw new Error('Invalid argument: ' + argv[i]);
    result[argv[i].slice(2)] = argv[++i];
  }
  for (const key of ['runtime-dir', 'scene-plan', 'model-dir', 'output', 'duration', 'gap-ms']) {
    if (!result[key]) throw new Error('Missing --' + key);
  }
  return result;
}

async function digestFile(path) {
  const bytes = await readFile(path);
  return createHash('sha256').update(bytes).digest('hex');
}

function writeWav(samples, sampleRate) {
  const output = Buffer.alloc(44 + samples.length * 2);
  output.write('RIFF', 0);
  output.writeUInt32LE(36 + samples.length * 2, 4);
  output.write('WAVE', 8);
  output.write('fmt ', 12);
  output.writeUInt32LE(16, 16);
  output.writeUInt16LE(1, 20);
  output.writeUInt16LE(1, 22);
  output.writeUInt32LE(sampleRate, 24);
  output.writeUInt32LE(sampleRate * 2, 28);
  output.writeUInt16LE(2, 32);
  output.writeUInt16LE(16, 34);
  output.write('data', 36);
  output.writeUInt32LE(samples.length * 2, 40);
  let peak = 0;
  for (const value of samples) {
    if (!Number.isFinite(value)) throw new Error('Nabra returned non-finite audio samples.');
    peak = Math.max(peak, Math.abs(value));
  }
  const scale = peak > 0.999 ? 0.999 / peak : 1;
  for (let i = 0; i < samples.length; i++) {
    const value = Math.max(-1, Math.min(1, samples[i] * scale));
    output.writeInt16LE(value < 0 ? Math.round(value * 0x8000) : Math.round(value * 0x7fff), 44 + i * 2);
  }
  return output;
}

async function main() {
  const args = readArgs(process.argv.slice(2));
  const runtimeDir = resolve(args['runtime-dir']);
  const modelDir = resolve(args['model-dir']);
  const planPath = resolve(args['scene-plan']);
  const outputPath = resolve(args.output);
  const duration = Number(args.duration);
  const gapMs = Number(args['gap-ms']);
  if (!Number.isInteger(duration) || duration < 1 || duration > 90) throw new Error('Duration must be an integer from 1 to 90 seconds.');
  if (!Number.isInteger(gapMs) || gapMs < 0 || gapMs > 2500) throw new Error('Scene gap must be from 0 to 2500 milliseconds.');

  const modelPath = join(modelDir, 'model_fp16.onnx');
  const voicePath = join(modelDir, 'af_msa.bin');
  await Promise.all([access(modelPath), access(voicePath)]);
  console.log('Checking local Nabra model integrity...');
  const hashes = await Promise.all([digestFile(modelPath), digestFile(voicePath)]);
  if (hashes[0] !== MODEL_SHA256) throw new Error('Nabra model SHA-256 mismatch. Re-download it from Settings.');
  if (hashes[1] !== VOICE_SHA256) throw new Error('Nabra voice pack SHA-256 mismatch. Re-download it from Settings.');

  const plan = JSON.parse(await readFile(planPath, 'utf8'));
  if (plan.schema_version !== '3.1' || !Array.isArray(plan.scenes) || plan.scenes.length < 2 || plan.scenes.length > 12) {
    throw new Error('ScenePlan schema v3.1 with 2–12 scenes is required.');
  }
  for (let i = 0; i < plan.scenes.length; i++) {
    const scene = plan.scenes[i];
    if (typeof scene.text !== 'string' || !scene.text.trim() || [...scene.text].length > 80) {
      throw new Error('Scene ' + (i + 1) + ' has empty text or exceeds 80 characters.');
    }
  }

  // Load the ESM entry explicitly. The upstream CommonJS build contains an
  // espeak bundle that uses import.meta.url and therefore cannot run via require().
  const nabraEntry = pathToFileURL(join(runtimeDir, 'node_modules', 'nabra-tts', 'dist', 'index.js')).href;
  const { NabraTTS } = await import(nabraEntry);
  const wasmDir = resolve(runtimeDir, 'node_modules', 'onnxruntime-web', 'dist');
  // Model/voice fetch() uses this loopback-only endpoint. ONNX Runtime's
  // ESM loader must NOT receive HTTP URLs for its WASM JavaScript module.
  const localFiles = new Map([['/model.onnx', modelPath], ['/voice.bin', voicePath]]);
  const server = createServer(async (request, response) => {
    try {
      const url = new URL(request.url || '/', 'http://127.0.0.1');
      const file = localFiles.get(url.pathname);
      if (!file) {
        response.writeHead(404).end('Not found');
        return;
      }
      const fileInfo = await stat(file);
      if (!fileInfo.isFile()) {
        response.writeHead(404).end('Not found');
        return;
      }
      response.setHeader('Content-Length', String(fileInfo.size));
      response.setHeader('Content-Type', 'application/octet-stream');
      createReadStream(file).pipe(response);
    } catch {
      if (!response.headersSent) response.writeHead(404);
      response.end('Local TTS asset not found');
    }
  });
  await new Promise((resolveListen, rejectListen) => {
    server.once('error', rejectListen);
    server.listen(0, '127.0.0.1', resolveListen);
  });
  const port = server.address().port;
  const localBase = 'http://127.0.0.1:' + port;
  const originalFetch = globalThis.fetch.bind(globalThis);
  globalThis.fetch = (input, init) => {
    const target = typeof input === 'string' ? input : input.url;
    const url = new URL(target);
    if (url.protocol !== 'http:' || url.hostname !== '127.0.0.1' || Number(url.port) !== port) {
      return Promise.reject(new Error('Network access is disabled during local Nabra synthesis.'));
    }
    return originalFetch(input, init);
  };

  let tts;
  try {
    console.log('Loading Nabra FP16 on local CPU/WASM...');
    const wasmPaths = {
      // ONNX Runtime dynamically imports this ESM module; Node requires file: or data: URLs.
      mjs: pathToFileURL(join(wasmDir, 'ort-wasm-simd-threaded.mjs')).href,
      // Emscripten's Node loader reads the .wasm binary from this native filesystem path.
      wasm: join(wasmDir, 'ort-wasm-simd-threaded.wasm')
    };
    tts = await NabraTTS.load({
      dtype: 'fp16',
      device: 'wasm',
      worker: false,
      modelUrl: localBase + '/model.onnx',
      voiceUrl: localBase + '/voice.bin',
      wasmPaths,
      cache: false,
      numThreads: 1,
      normalize: false
    });

    const count = plan.scenes.length;
    const totalSamples = duration * SAMPLE_RATE;
    const baseSamples = Math.floor(totalSamples / count);
    const remainder = totalSamples % count;
    const gapSamples = Math.round(gapMs * SAMPLE_RATE / 1000);
    const aligned = new Float32Array(totalSamples);
    let offset = 0;
    let hasSpeech = false;

    for (let i = 0; i < count; i++) {
      const scene = plan.scenes[i];
      console.log('Generating Arabic speech for scene ' + (i + 1) + '/' + count + '...');
      const generated = await tts.generate(scene.text.trim(), { speed: 1.0 });
      if (generated.sampleRate !== SAMPLE_RATE || !(generated.audio instanceof Float32Array)) {
        throw new Error('Nabra returned an unsupported sample rate or audio buffer.');
      }
      const segmentSamples = baseSamples + (i < remainder ? 1 : 0);
      const availableSamples = segmentSamples - gapSamples;
      if (availableSamples < 0 || generated.audio.length > availableSamples) {
        const actual = (generated.audio.length / SAMPLE_RATE).toFixed(2);
        const available = Math.max(0, availableSamples / SAMPLE_RATE).toFixed(2);
        throw new Error('Speech in scene ' + (i + 1) + ' is ' + actual +
          's but only ' + available + 's fit. Shorten the scene text or increase video duration.');
      }
      aligned.set(generated.audio, offset);
      if (generated.audio.length) hasSpeech = true;
      offset += segmentSamples;
    }
    if (!hasSpeech) throw new Error('Nabra returned no speech for the ScenePlan.');
    const wav = writeWav(aligned, SAMPLE_RATE);
    await mkdir(dirname(outputPath), { recursive: true });
    await writeFile(outputPath, wav);
    const validation = await readFile(outputPath);
    if (validation.length !== wav.length || validation.toString('ascii', 0, 4) !== 'RIFF' ||
        validation.toString('ascii', 8, 12) !== 'WAVE' || validation.readUInt32LE(24) !== SAMPLE_RATE ||
        validation.readUInt16LE(22) !== 1 || validation.length <= 44) {
      throw new Error('Generated WAV failed integrity validation.');
    }
    console.log('Nabra offline Arabic TTS: PASS — ' + duration + 's, ' + SAMPLE_RATE + 'Hz mono WAV.');
  } finally {
    if (tts) await tts.dispose();
    await new Promise((resolveClose) => server.close(() => resolveClose()));
  }
}

main().catch((error) => {
  console.error('Nabra TTS error: ' + (error && error.stack ? error.stack : String(error)));
  process.exitCode = 1;
});
