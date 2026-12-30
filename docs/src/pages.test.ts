import { expect, it } from "vitest";
import { route } from "./pages";
it("restores deep links and rejects unknown routes", () => {
  expect(route("#api")).toBe("api");
  for (const hash of ["", "#constructor", "#unknown"])
    expect(route(hash)).toBe("start");
});
