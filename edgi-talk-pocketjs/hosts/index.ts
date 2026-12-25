// The built-in host contracts (hosts/<id>/pocket.host.json), checked and frozen.
import { builtinProfile, type PocketProfile } from "../framework/src/profile.ts";
import profileEdgiTalkDocument from "./rtthread-edgi-talk.host.json" with { type: "json" };

export const POCKET_PROFILES = {
  "rtthread-edgi-talk": builtinProfile(profileEdgiTalkDocument),
} as const satisfies Readonly<Record<string, PocketProfile>>;

export type BuiltinProfileId = keyof typeof POCKET_PROFILES;
/** The host contract of a built-in profile, relative to this directory. */
export const builtinProfileFile = (id: BuiltinProfileId): string => `${id}/pocket.host.json`;
