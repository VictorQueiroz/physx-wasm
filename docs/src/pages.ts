export const pages = {
  start: "Quickstart",
  worlds: "World lifecycle",
  api: "API reference",
  wasm: "WASM module",
  example: "Pallet drop",
};
export function route(hash: string) {
  const key = hash.slice(1);
  return Object.hasOwn(pages, key) ? (key as keyof typeof pages) : "start";
}
