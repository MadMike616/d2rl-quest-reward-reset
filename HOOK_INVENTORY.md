# Hook Inventory — Quest Reward Reset

## Plugin metadata

| Field | Value |
|---|---|
| Plugin name | Quest Reward Reset |
| Plugin ID | madmike-quest-reward-reset |
| Release version | 1.1.3 |
| Inventory updated | 2026-12-18 |
| Source revision | v1.1.3 release source; exact commit recorded in release-manifest.json |
| D2R build(s) audited | Not validated |
| D2RLoader SDK / Plugin ABI | SDK 0.5.0, ABI 5 |
| Audit status | Complete |

## Scope and method

Inspected the plugin source under `src/`, `CMakeLists.txt`, and `README.md` for plugin-owned hooks or patches that intercept or modify native or operating-system targets. The only direct hook site is the thread-scoped Win32 `WH_GETMESSAGE` hook in `src/plugin.cpp`. Quest-state and synchronization RVAs are validated helper calls and are not installed as hook targets. There are no hook-site changes from v1.0.24. On a fresh install that writes mod files, hook installation waits until the next launch so the game can load those files first.

Numeric native addresses are reported as RVAs. This Win32 hook has no native address, so its identifier is N/A.

## Hook sites

| Site ID | Type | Target | Address / identifier | Operation | Guard / validation | Source reference | Notes |
|---|---|---|---|---|---|---|---|
| H-01 | Win32 input-message | Active D2R game-window message queue, `WH_GETMESSAGE` | N/A | `SetWindowsHookExW` installs `GameMessageHookCallback` on the game-window thread | Resolves an active window belonging to the current process, obtains its thread ID, and pins the callback module | `src/plugin.cpp` — `TryInstallGameMessageHook` | Retries when a token tooltip needs right-click handling; forwards via `CallNextHookEx` and removes the hook during plugin shutdown. |

## Known collision overlaps

| Other plugin | Shared target | Relationship | Evidence / notes |
|---|---|---|---|
| Shared Stash Page Text | `WH_GETMESSAGE` on the D2R host thread | Possible shared thread message-hook chain | Both source inventories register `WH_GETMESSAGE` hooks; active window and thread lifetime determine whether they coexist. |

## Audit notes

This is a source-level hook-site audit. No specific D2R build was audited or runtime-validated for this inventory. Quest helper RVAs and their expected-byte witnesses are build-specific and are guarded in source, but those helper calls are outside the hook-site inventory.

Release 1.1.1 review: no native hook, patch, vtable, or OS input/message hook targets changed. Existing validation limits remain applicable.

ABI 5 migration (2026-12-06): source-owned hook sites and expected-byte witnesses are retained from this plugin's own baseline. Rebuilt for D2RLoader 1.4.0-beta. Existing audit limitations remain; in-game verification is pending.


Release preparation 2026-12-08: verified against the authoritative repaired source. Native profiles, assembly adapters, interception addresses and expected byte contracts are unchanged. Only the normal-probability Release build is distributed.

Development 2026-12-11: `misc.txt` merge validation and creator attribution updated in `src/misc_table.cpp`; native and OS hook sites, expected-byte checks, and quest-reset behavior are unchanged from v1.1.2.

2026-12-18 release review: native interception sites, byte guards and data formats are unchanged from this plugin’s maintained baseline. Build/package changes introduce no additional hooks. Release-specific automated checks and game-test limits are recorded in the release manifest.
