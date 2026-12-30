import js from "@eslint/js";
import ts from "typescript-eslint";
import hooks from "eslint-plugin-react-hooks";
import react from "eslint-plugin-react";
export default ts.config(
  { ignores: ["dist/**", ".vercel/**"] },
  {
    files: ["**/*.{js,mjs,cjs,jsx,ts,mts,cts,tsx}"],
    extends: [
      js.configs.recommended,
      ...ts.configs.recommended,
      react.configs.flat.recommended,
      react.configs.flat["jsx-runtime"],
      hooks.configs.flat.recommended,
    ],
    settings: { react: { version: "detect" } },
    rules: { "react/prop-types": "off" },
  },
);
