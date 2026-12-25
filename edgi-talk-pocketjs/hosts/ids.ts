/** Names reserved by the profiles shipped with this framework distribution. */
export const BUILTIN_PROFILE_IDS: readonly string[] = ["rtthread-edgi-talk"];

/** CLI command words cannot identify a profile. */
export const PROFILE_COMMAND_WORDS: readonly string[] = [
  "build", "check", "compile", "create", "devtools", "help", "show", "tape", "target",
  "dev", "hw", "play", "psplink", "host", "profile", "sdk", "catalog", "project", "status",
  "pack",
];
