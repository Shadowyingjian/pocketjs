import { resolve } from "node:path";
import { compileApplication } from "./compile-app.ts";

const root = resolve(import.meta.dir, "..");
const config = resolve(root, "platforms/rt-thread/edgi-talk/demo/pocket.host.config.ts");
const output = resolve(root, "platforms/rt-thread/edgi-talk/demo/.pocket-build/rtthread/edgi-talk-demo.pkb");

const result = await compileApplication({
  configPath: config,
  projectRoot: resolve(root, "platforms/rt-thread/edgi-talk/demo"),
  output,
  log: line => console.log(line),
});
console.log(`PocketJS bundle: ${result.bundle ?? output}`);
