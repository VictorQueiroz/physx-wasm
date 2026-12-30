import { Example } from "./trials/Example";
import { useSyncExternalStore } from "react";
import { createUI, ScrollArea, View, Text, Button } from "ludic-canvas";
import { Diagram } from "./diagram";
import { pages, route } from "./pages";
import { Guide, Action, green, ink, line, muted, row } from "./guide";

function subscribe(update: () => void) {
  window.addEventListener("resize", update);
  window.addEventListener("hashchange", update);
  return () => {
    window.removeEventListener("resize", update);
    window.removeEventListener("hashchange", update);
  };
}
function App() {
  const page = useSyncExternalStore(subscribe, () => route(location.hash));
  const screen = useSyncExternalStore(subscribe, () => innerWidth);
  const wide = screen >= 850;
  const frame = Math.min(screen, 1200);
  const inset = wide ? 40 : 16;
  const width = frame - (wide ? 224 : 0) - inset * 2;
  const nav = (
    <View
      style={{
        flexDirection: wide ? "column" : "row",
        flexWrap: "wrap",
        gap: 4,
        padding: wide ? 16 : 6,
        width: wide ? 224 : "100%",
      }}
    >
      {Object.entries(pages).map(([id, label], i) => (
        <View key={id}>
          {wide && (i === 0 || i === 2 || id === "example") && (
            <Text
              style={{
                color: muted,
                fontSize: 12,
                weight: 0.06,
                letterSpacing: 0.1,
                marginLeft: 12,
                marginTop: 22,
                marginBottom: 12,
              }}
            >
              {i === 0 ? "GUIDE" : id === "example" ? "EXAMPLES" : "REFERENCE"}
            </Text>
          )}
          <Button
            label={label}
            onPress={() => {
              location.hash = id;
            }}
            style={{
              paddingX: wide ? 12 : 8,
              paddingY: 10,
              borderRadius: 7,
              background: id === page ? "#def6ef" : "#ffffff",
            }}
            hoverStyle={{ background: "#eff6f5" }}
          >
            <Text
              style={{
                color: id === page ? green : muted,
                fontSize: wide ? 16 : 14,
                weight: id === page ? 0.065 : 0,
              }}
            >
              {label}
            </Text>
          </Button>
        </View>
      ))}
    </View>
  );
  return (
    <View style={{ width: "100%", height: "100%", alignItems: "center" }}>
      <View
        style={{ ...row, width: frame, paddingX: inset, height: 72, gap: 10 }}
      >
        <Diagram logo />
        <Text style={{ fontSize: 20, weight: 0.09, color: ink }}>
          PhysX WASM
        </Text>
        {screen >= 520 && (
          <Text
            style={{
              fontSize: 14,
              color: green,
            }}
          >
            v0.1.0
          </Text>
        )}
        <View style={{ flex: 1 }} />
        {screen > 420 && (
          <Action
            label="npm"
            run={() =>
              window.open(
                "https://www.npmjs.com/package/@physx-wasm/core",
                "_blank",
                "noopener",
              )
            }
          />
        )}
        <Action
          label="GitHub"
          run={() =>
            window.open(
              "https://github.com/VictorQueiroz/physx-wasm",
              "_blank",
              "noopener",
            )
          }
        />
      </View>
      <View style={{ width: "100%", height: 1, background: line }} />
      <View style={{ width: frame, flexDirection: "row", flex: 1 }}>
        {wide && nav}
        <ScrollArea
          key={page}
          label="Documentation"
          style={{ width: frame - (wide ? 224 : 0), height: "100%" }}
        >
          {!wide && nav}
          <View
            style={{
              paddingX: inset,
              paddingTop: wide ? 36 : 16,
              paddingBottom: 60,
              gap: 16,
            }}
          >
            <Text style={{ color: muted, fontSize: 15 }}>
              {page === "example" ? "Examples" : "Documentation"} /{" "}
              {pages[page]}
            </Text>
            {page !== "start" && (
              <Text style={{ color: ink, fontSize: 34, weight: 0.075 }}>
                {pages[page]}
              </Text>
            )}
            {page === "example" ? (
              <Example width={width} />
            ) : (
              <Guide page={page} width={width} />
            )}
            {page === "start" && (
              <View style={{ alignSelf: "flex-start" }}>
                <Action
                  active
                  label="Examples: Pallet drop"
                  run={() => {
                    location.hash = "example";
                  }}
                />
              </View>
            )}
          </View>
        </ScrollArea>
      </View>
    </View>
  );
}
const status = document.querySelector("p")!;
createUI({
  fonts: ["inter", "mono"].map((name) => ({
    name,
    atlas: "/fonts/" + name + ".png",
    metrics: "/fonts/" + name + ".json",
  })),
  textSelection: true,
  canvas: document.querySelector("canvas")!,
  clearColor: "#ffffff",
  renderer: "auto",
})
  .then((ui) => {
    ui.render(<App />);
    status.hidden = true;
    import.meta.hot?.dispose(() => ui.destroy());
  })
  .catch((error) => {
    console.error(error);
    status.textContent =
      "WebGL or WebAssembly unavailable. Read the guide on GitHub: ";
    const link = document.createElement("a");
    link.href = "https://github.com/VictorQueiroz/physx-wasm#readme";
    link.textContent = "PhysX WASM README";
    status.append(link);
  });
