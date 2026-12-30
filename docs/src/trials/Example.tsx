import { useEffect, useState } from "react";
import { Image, Text, View, useUIRoot } from "ludic-canvas";
import { Action, Body, Title, ink, row } from "../guide";
import { initial } from "./world";
import { paint, size } from "./paint";
import { run, supported } from "./run";

export function Example({ width }: { width: number }) {
  const root = useUIRoot();
  const [src, setSrc] = useState<string>();
  const [request, setRequest] = useState<{ parallel: boolean }>();
  const [status, setStatus] = useState("Choose a mode to start.");
  const [scores, setScores] = useState<[string, string]>(["-", "-"]);
  const [workers, setWorkers] = useState(supported);
  useEffect(() => {
    const canvas = document.createElement("canvas");
    canvas.width = size * 2 + 8;
    canvas.height = size;
    const ctx = canvas.getContext("2d")!;
    paint(ctx, initial(0), 0);
    ctx.translate(size + 8, 0);
    paint(ctx, initial(1), 1);
    ctx.resetTransform();
    const image = root.createLiveImage!(canvas);
    const attach = requestAnimationFrame(() => setSrc(image.id));
    const controller = new AbortController();
    const { signal } = controller;
    async function start(parallel: boolean) {
      await run(
        parallel,
        ctx,
        () => image.update(),
        (message, time) => {
          if (signal.aborted) return;
          setStatus(message);
          if (time !== undefined)
            setScores((old) =>
              parallel
                ? [old[0], time.toFixed(1) + " ms"]
                : [time.toFixed(1) + " ms", old[1]],
            );
        },
        signal,
      );
    }
    async function play(parallel: boolean) {
      try {
        await start(parallel);
      } catch {
        if (signal.aborted) return;
        if (parallel) {
          setWorkers(false);
          setStatus("Workers unavailable. Retrying locally.");
          await play(false);
        } else setStatus("Cannot load PhysX. Check your connection and retry.");
      }
    }
    if (request) void play(request.parallel);
    return () => {
      cancelAnimationFrame(attach);
      controller.abort();
      image.dispose();
    };
  }, [root, request]);
  const start = (parallel: boolean) => {
    setStatus("Preparing worlds...");
    setRequest({ parallel });
  };
  const w = Math.min(width, 660);
  return (
    <>
      <Body>
        Test two release heights for a robotic pallet loader. Drop 40 boxes per
        world from 2 m and 4 m. The second stack also offsets alternate rows.
      </Body>
      <View style={{ ...row, gap: 8, flexWrap: "wrap" }}>
        <Action
          label="Single thread"
          active={!request?.parallel || !workers}
          run={() => start(false)}
        />
        {workers && (
          <Action
            label="Two workers"
            active={request?.parallel}
            run={() => start(true)}
          />
        )}
      </View>
      <Image
        src={src}
        style={{ width: w, height: (w * size) / (size * 2 + 8) }}
      />
      <Text announce style={{ color: ink, fontSize: 16 }}>
        {status}
      </Text>
      <Text style={{ color: ink, fontSize: 16, lineHeight: 1.5 }}>
        Single: {scores[0]} / Workers: {workers ? scores[1] : "unavailable"}
      </Text>
      <Title>What the numbers mean</Title>
      <Body>
        Each run advances both worlds by 360 steps at 120 Hz. The display plots
        box centers, not rotations. Times add up 60 batches of simulation and
        drawing, including worker communication but excluding startup, playback
        delays and GPU presentation. Lower is faster. Run both modes again to
        check variation.
      </Body>
      <Body>
        Single thread steps the worlds in sequence. Two workers run one reactor
        each and draw offscreen when available. The solver inside each world is
        still single-threaded. Small trials may cost more to send than to
        compute.
      </Body>
      <Title>Why independent worlds?</Title>
      <Body>
        Robotics teams can try different placements without one trial affecting
        another. Makoviychuk et al. (2021) used parallel GPU environments for
        robot learning in Isaac Gym. This CPU example borrows the independent
        trials, not their GPU implementation or performance claims.
      </Body>
      <View style={{ alignSelf: "flex-start" }}>
        <Action
          label="Read the Isaac Gym paper"
          run={() =>
            window.open(
              "https://arxiv.org/abs/2108.10470",
              "_blank",
              "noopener",
            )
          }
        />
      </View>
    </>
  );
}
