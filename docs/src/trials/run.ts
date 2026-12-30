import { paint, size } from "./paint";
import { frames, initial, loadModule, world } from "./world";
import type { Result, Start } from "./worker";

export function capacity(cores: number, workers: boolean, memory?: number) {
  return workers && cores >= 3 && (memory === undefined || memory >= 4);
}
export function supported() {
  return capacity(
    navigator.hardwareConcurrency,
    typeof Worker === "function",
    (navigator as Navigator & { deviceMemory?: number }).deviceMemory,
  );
}

function remote(signal: AbortSignal) {
  const worker = new Worker(new URL("./worker.ts", import.meta.url), {
    type: "module",
  });
  signal.addEventListener("abort", () => worker.terminate(), { once: true });
  // One outstanding request per world: the reply hands the snapshot back to the host.
  return (data: Start | null) =>
    new Promise<Result>((resolve, reject) => {
      const timer = setTimeout(() => fail(), 5000);
      function clear() {
        clearTimeout(timer);
        signal.removeEventListener("abort", fail);
        worker.onmessage = null;
        worker.onerror = null;
        worker.onmessageerror = null;
      }
      function fail() {
        clear();
        reject(new Error("Worker unavailable"));
      }
      signal.addEventListener("abort", fail);
      worker.onerror = worker.onmessageerror = fail;
      worker.onmessage = ({ data }) => {
        clear();
        resolve(data);
      };
      try {
        worker.postMessage(data);
      } catch {
        fail();
      }
    });
}
type Report = (message: string, ms?: number) => void;
export async function run(
  parallel: boolean,
  ctx: CanvasRenderingContext2D,
  update: () => void,
  report: Report,
  signal: AbortSignal,
) {
  const module = await loadModule(signal);
  signal.throwIfAborted();
  const pool = new AbortController();
  const stop = () => pool.abort();
  signal.addEventListener("abort", stop);
  const cleanup: (() => void)[] = [];
  const shared =
    parallel &&
    globalThis.crossOriginIsolated &&
    typeof SharedArrayBuffer === "function";
  try {
    const advance = await Promise.all(
      [0, 1].map(async (trial) => {
        const xy = initial(trial);
        const target = shared
          ? new Float32Array(new SharedArrayBuffer(xy.byteLength))
          : xy;
        if (shared) target.set(xy);
        const draw = (result: Result) => {
          const positions = result.xy ?? target;
          ctx.save();
          ctx.translate(trial * (size + 8), 0);
          if (result.bitmap) {
            ctx.drawImage(result.bitmap, 0, 0);
            result.bitmap.close();
          } else paint(ctx, positions, trial);
          // Read the worker snapshot only after its reply, before the next advance.
          ctx.fillStyle = "#ffffff";
          ctx.font = "21px monospace";
          ctx.fillText(
            (trial ? "B" : "A") + "   Box 1: " + positions[1].toFixed(2) + " m",
            18,
            32,
          );
          ctx.restore();
        };
        if (parallel) {
          const request = remote(pool.signal);
          await request({ trial, module, xy: target });
          return async () => draw(await request(null));
        }
        const local = world(module, xy);
        cleanup.push(local.close);
        return async () => draw({ xy: local.advance() });
      }),
    );
    const label = parallel
      ? "2 workers / " + (shared ? "shared memory" : "messages")
      : "Single thread";
    report(label + " / Running");
    let total = 0;
    for (let frame = 0; frame < frames; frame++) {
      signal.throwIfAborted();
      const start = performance.now();
      await Promise.all(advance.map((step) => step()));
      total += performance.now() - start;
      update();
      if (frame + 1 < frames)
        await new Promise((resolve) => setTimeout(resolve, 50));
    }
    report(label + " / Complete", total);
  } finally {
    stop();
    signal.removeEventListener("abort", stop);
    cleanup.forEach((close) => close());
  }
}
