import { chromium } from "playwright-core";
import assert from "node:assert/strict";
const base = process.argv[2] ?? "http://localhost:4173/";
const browser = await chromium.launch({
  executablePath: process.env.CHROME_PATH ?? "/usr/bin/google-chrome",
  args: ["--enable-unsafe-swiftshader"],
});
try {
  for (const mode of ["shared", "messages", "limited", "blocked", "low"]) {
    const page = await browser.newPage({
      viewport: { width: mode === "low" ? 375 : 1200, height: 860 },
    });
    const errors: string[] = [];
    page.on("pageerror", (e) => errors.push(e.message));
    let workers = 0;
    page.on("worker", () => workers++);
    await page.addInitScript((mode) => {
      Object.defineProperties(navigator, {
        hardwareConcurrency: { value: mode === "low" ? 2 : 8 },
        deviceMemory: { value: 8 },
      });
      if (mode === "blocked")
        Object.defineProperty(window, "Worker", { value: undefined });
      if (mode === "limited") {
        let count = 0;
        window.Worker = class extends Worker {
          constructor(url: string | URL, options?: WorkerOptions) {
            if (++count > 1) throw new Error("Worker quota");
            super(url, options);
          }
        };
      }
      if (mode === "messages")
        Object.defineProperty(window, "SharedArrayBuffer", {
          value: undefined,
        });
    }, mode);
    await page.goto(base + "#example");
    const single = page.getByRole("button", { name: "Single thread" });
    const parallel = page.getByRole("button", { name: "Two workers" });
    await single.waitFor();
    if (mode === "blocked" || mode === "low") {
      assert.equal(await parallel.count(), 0);
      await single.click();
    } else await parallel.click();
    const expected =
      mode === "shared"
        ? "2 workers / shared memory"
        : mode === "messages"
          ? "2 workers / messages"
          : "Single thread";
    await page
      .getByText(expected + " / Complete", { exact: true })
      .waitFor({ timeout: 20000 });
    if (mode === "limited") assert.equal(await parallel.count(), 0);
    else assert.equal(workers, expected === "Single thread" ? 0 : 2);
    assert.equal(page.workers().length, 0);
    assert.deepEqual(errors, []);
    console.log(mode, expected, "OK");
    await page.close();
  }
} finally {
  await browser.close();
}
