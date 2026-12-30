import { Button, Text, View } from "ludic-canvas";
import { useState } from "react";
import { Diagram } from "./diagram";
import { pages } from "./pages";
export const ink = "#142c30",
  green = "#007864",
  muted = "#495f65",
  line = "#dee7e6";
export const row = { flexDirection: "row", alignItems: "center" } as const;
export function Title({ children }: { children: string }) {
  return (
    <Text style={{ fontSize: 25, weight: 0.065, color: ink, marginTop: 12 }}>
      {children}
    </Text>
  );
}
export function Body({ children }: { children: string }) {
  return (
    <Text style={{ fontSize: 17, lineHeight: 1.5, color: muted }}>
      {children}
    </Text>
  );
}
export function Action({
  label,
  run,
  active = false,
}: {
  label: string;
  run: () => void;
  active?: boolean;
}) {
  return (
    <Button
      label={label}
      onPress={run}
      style={{
        background: active ? green : "#edf4f2",
        borderRadius: 7,
        paddingX: 14,
        paddingY: 10,
      }}
      hoverStyle={{ background: active ? "#005e52" : "#d7ebe6" }}
    >
      <Text
        style={{ fontSize: 15, color: active ? "#ffffff" : ink, weight: 0.045 }}
      >
        {label}
      </Text>
    </Button>
  );
}
export function Code({
  code,
  lang = "JavaScript",
}: {
  code: string;
  lang?: string;
}) {
  const [status, setStatus] = useState("Copy");
  async function copy() {
    try {
      await navigator.clipboard.writeText(code);
      setStatus("Copied");
    } catch {
      window.prompt("Copy this code", code);
    }
  }
  return (
    <View
      style={{ background: "#14282e", borderRadius: 10, padding: 18, gap: 12 }}
    >
      <View style={{ ...row, justifyContent: "space-between" }}>
        <Text style={{ color: "#afc6c9", fontSize: 14 }}>{lang}</Text>
        <Button
          label="Copy code"
          onPress={copy}
          style={{
            paddingX: 9,
            paddingY: 5,
            background: "#284147",
            borderRadius: 5,
          }}
          hoverStyle={{ background: "#38555a" }}
        >
          <Text style={{ fontSize: 14, color: "#ffffff" }}>{status}</Text>
        </Button>
      </View>
      <Text
        style={{
          fontSize: 14,
          fontFamily: "mono",
          lineHeight: 1.5,
          color: "#91efd2",
          textWrap: "anywhere",
        }}
      >
        {code}
      </Text>
    </View>
  );
}
const snippets = {
  worlds: [
    "World lifecycle",
    "One world owns one reactor. Its floor is at y = 0 and gravity is -9.81 m/s². Boxes use center coordinates in meters. A half extent of 0.5 makes a one-meter cube.",
    "const a = await createWorld();\ntry {\n  const box = a.addBox(0, 3, 0);\n  a.step(1 / 120);\n  console.log(box.position());\n} finally {\n  a.dispose();\n}",
    "Dispose the world when finished. Calling dispose again is safe. Reading an old body or stepping a disposed world throws.",
  ],
  wasm: [
    "WASM module",
    "The JavaScript entry uses Node WASI. For another host, load the exported binary and supply WASI Preview 1 imports. Initialize the reactor before calling open().",
    'const url = import.meta.resolve(\n  "@physx-wasm/core/physx-wasm.wasm"\n);',
    "This is a CPU build with inline task dispatch. It exposes a small reactor interface, not the entire C++ SDK. Run independent instances for isolated simulations.",
  ],
};
export function Guide({
  page,
  width,
}: {
  page: Exclude<keyof typeof pages, "example">;
  width: number;
}) {
  if (page === "api")
    return (
      <>
        {[
          [
            "createWorld()",
            "Returns a Promise for an isolated World. Each instance has its own floor and gravity.",
          ],
          [
            "world.addBox(x, y, z, halfExtent?)",
            "Returns a Body. Coordinates must be finite and within -1,000,000 to 1,000,000. Half extent ranges from 0.001 to 1,000 meters and defaults to 0.5.",
          ],
          [
            "world.step(dt?)",
            "Advance by 0.000001 to 0.1 seconds. The default is 1/120 second.",
          ],
          [
            "body.position()",
            "Read [x, y, z] in meters. The body is valid only while its world is active.",
          ],
          [
            "world.dispose()",
            "Release the world and invalidate all body handles.",
          ],
          [
            "verify()",
            "Run the packaged smoke suite. Await this promise to catch failures.",
          ],
        ].map(([title, body]) => (
          <View key={title} style={{ gap: 10 }}>
            <Title>{title}</Title>
            <Body>{body}</Body>
          </View>
        ))}
      </>
    );
  if (page !== "start") {
    const [, intro, code, end] = snippets[page];
    return (
      <>
        <Body>{intro}</Body>
        <Code code={code} />
        <Body>{end}</Body>
      </>
    );
  }
  return (
    <>
      <View
        style={{
          ...row,
          background: "#effaf7",
          borderRadius: 14,
          overflow: "hidden",
          minHeight: 218,
        }}
      >
        <View style={{ flex: 1, padding: 26, gap: 12 }}>
          <Text
            style={{
              color: green,
              fontSize: 13,
              letterSpacing: 0.1,
              weight: 0.07,
            }}
          >
            GETTING STARTED
          </Text>
          <Text
            style={{
              color: ink,
              fontSize: width < 440 ? 34 : 44,
              weight: 0.085,
            }}
          >
            PhysX WASM
          </Text>
          <Body>
            Run CPU physics in Node.js with a precompiled WebAssembly module. No
            native build required.
          </Body>
        </View>
        {width >= 700 && <Diagram />}
      </View>
      <Title>Installation</Title>
      <Body>Use Node.js 22 or later. Install the package in your project:</Body>
      <Code lang="Terminal" code="npm install @physx-wasm/core" />
      <Title>Your first simulation</Title>
      <Body>
        Drop a one-meter box from ten meters. Step the world 120 times to
        simulate one second, then read the center of the box.
      </Body>
      <Code
        code={
          'import { createWorld } from "@physx-wasm/core";\n\nconst world = await createWorld();\ntry {\n  const box = world.addBox(0, 10, 0);\n  for (let i = 0; i < 120; i++) world.step();\n  console.log(box.position());\n} finally {\n  world.dispose();\n}'
        }
      />
      <Body>
        Save as drop.mjs and run node drop.mjs. The center should be near y =
        5.05 meters. Node may print an experimental WASI warning.
      </Body>
    </>
  );
}
