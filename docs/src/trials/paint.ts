export const size = 480;
export function paint(
  ctx: CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D,
  xy: Float32Array,
  trial: number,
) {
  ctx.fillStyle = "#112d34";
  ctx.fillRect(0, 0, size, size);
  ctx.fillStyle = "#204047";
  for (let i = 0; i < size; i += 40) {
    ctx.fillRect(i, 0, 1, size);
    ctx.fillRect(0, i, size, 1);
  }
  ctx.fillStyle = "#87adae";
  ctx.fillRect(0, 440, size, 2);
  for (let i = 0; i < xy.length; i += 2) {
    const x = 240 + xy[i] * 40 - 19,
      y = 440 - xy[i + 1] * 40 - 19;
    ctx.fillStyle = trial ? "#ffbf51" : "#47d8b7";
    ctx.fillRect(x, y, 38, 38);
    ctx.fillStyle = trial ? "#ffe1a2" : "#a6fae6";
    ctx.fillRect(x, y, 38, 5);
  }
}
