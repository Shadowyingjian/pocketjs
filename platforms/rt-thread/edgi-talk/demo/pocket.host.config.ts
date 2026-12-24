import { defineHostConfig } from "@pocketjs/framework/host-config";

export default defineHostConfig({
  host: "../pocket.host.json",
  app: {
    id: "dev.pocket-nexus.edgi-talk-demo",
    title: "PocketJS Edgi-Talk Demo",
    version: "0.1.0",
    entry: "main.tsx",
    output: "edgi-talk-demo",
    framework: "solid",
    viewport: { fixed: { logical: [480, 800], presentation: "integer-fit" } },
    features: ["text.glyphs.baked", "input.touch"],
  },
});
