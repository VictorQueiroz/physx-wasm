import { paint, size } from "./paint";
import { world } from "./world";
export interface Start {
  module: WebAssembly.Module;
  trial: number;
  xy: Float32Array;
}
export interface Result {
  bitmap?: ImageBitmap;
  xy?: Float32Array;
}
let scene: ReturnType<typeof world>;
let ctx: OffscreenCanvasRenderingContext2D | null = null;
let trial: number;
let shared: boolean;
function send(result: Result, transfer: Transferable[] = []) {
  self.postMessage(result, { transfer });
}
self.onmessage = ({ data }: MessageEvent<Start | null>) => {
  if (data) {
    trial = data.trial;
    scene = world(data.module, data.xy);
    shared = !(data.xy.buffer instanceof ArrayBuffer);
    try {
      ctx = new OffscreenCanvas(size, size).getContext("2d");
    } catch {
      ctx = null;
    }
    send({});
    return;
  }
  const xy = scene.advance();
  if (ctx) {
    paint(ctx, xy, trial);
    const bitmap = ctx.canvas.transferToImageBitmap();
    send({ bitmap, xy: shared ? undefined : xy }, [bitmap]);
  } else send(shared ? {} : { xy });
};
