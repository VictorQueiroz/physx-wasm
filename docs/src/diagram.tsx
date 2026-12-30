import { Image, useLiveImage } from "ludic-canvas";

export function cube(
  c: CanvasRenderingContext2D,
  x: number,
  y: number,
  r: number,
  gold = false,
) {
  c.save();
  c.translate(x, y);
  c.scale(r, r);
  const colors = gold
    ? ["#ffe697", "#ffc249", "#e48b17"]
    : ["#a1f4dc", "#46daba", "#0cad93"];
  const face = (points: number[], fill: string) => {
    c.beginPath();
    for (let i = 0; i < points.length; i += 2)
      c.lineTo(points[i], points[i + 1]);
    c.closePath();
    c.fillStyle = fill;
    c.fill();
    c.strokeStyle = "#153c38";
    c.lineWidth = 1.5 / r;
    c.lineJoin = "round";
    c.stroke();
  };
  face([-1, 0, 0, 0.5, 0, 1.6, -1, 1.1], colors[1]);
  face([0, 0.5, 1, 0, 1, 1.1, 0, 1.6], colors[2]);
  face([-1, 0, 0, -0.5, 1, 0, 0, 0.5], colors[0]);
  c.restore();
}
export function Diagram({ logo = false }) {
  const width = logo ? 32 : 340,
    height = logo ? 34 : 218;
  const src = useLiveImage(
    width,
    height,
    (c) => {
      if (logo) {
        cube(c, 16, 9, 14);
        return;
      }
      c.strokeStyle = "#bbded5";
      c.lineWidth = 1;
      for (let i = -12; i <= 12; i++)
        for (const dir of [-1, 1]) {
          c.beginPath();
          c.moveTo(0, 148 + i * 30 - dir * 85);
          c.lineTo(340, 148 + i * 30 + dir * 85);
          c.stroke();
        }
      const fade = c.createLinearGradient(0, 0, 120, 0);
      fade.addColorStop(0, "#effaf7");
      fade.addColorStop(1, "#effaf700");
      c.fillStyle = fade;
      c.fillRect(0, 0, width, height);
      c.fillStyle = "#15433d25";
      c.beginPath();
      c.moveTo(80, 143);
      c.lineTo(200, 83);
      c.lineTo(320, 143);
      c.lineTo(200, 203);
      c.fill();
      cube(c, 170, 83, 30);
      cube(c, 110, 113, 30);
      cube(c, 230, 113, 30);
      cube(c, 170, 143, 30);
      c.setLineDash([4, 4]);
      c.strokeStyle = "#396760";
      c.strokeRect(140, 48, 60, 95);
      c.setLineDash([]);
      cube(c, 170, 42, 30, true);
      cube(c, 272, 44, 14, true);
      cube(c, 78, 64, 11);
    },
    [logo],
  );
  return <Image src={src} style={{ width, height }} />;
}
