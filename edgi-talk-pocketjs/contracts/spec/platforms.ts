export * from "./platform-types.ts";
export * from "./capabilities.ts";
import { POCKET_CAPABILITIES } from "./capabilities.ts";
import {
  defineTargetRegistry, definePlatformContractRegistry,
  type TargetId,
} from "./platform-types.ts";

import { POCKET_PROFILES } from "../../hosts/index.ts";
import { targetProfile } from "../../hosts/contract.ts";

/** Compatibility inventory; software facts are owned by hosts/<id>/pocket.host.json. */
export const POCKET_TARGETS = defineTargetRegistry({
  "rtthread-edgi-talk": targetProfile(POCKET_PROFILES["rtthread-edgi-talk"]),
});

export type PocketTargetId = TargetId<typeof POCKET_TARGETS>;

export const POCKET_PLATFORM_CONTRACTS = definePlatformContractRegistry(
  POCKET_CAPABILITIES,
  POCKET_TARGETS,
);
