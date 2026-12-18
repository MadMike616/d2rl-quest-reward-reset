# Changelog

## 1.1.3

- Set reset-token `*Creator` fields to `MadMike` when that column exists, without adding it to other tables.
- Stop installation before editing files if the active `misc.txt` lacks a populated source column, with the missing column and token named in the log.
- Preserve reordered schemas, existing rows, empty extra columns, and the shared base-file fallback.

Windows x64; D2RLoader 1.4.1-beta, Plugin ABI 5. Preserve existing configuration and user data when updating.

## 1.1.2

- Update quest-reward reset tokens to Plugin ABI 5.
- Retain the corrected first-install completion checks and existing token behavior.

Windows x64; D2RLoader 1.4.1-beta, Plugin ABI 5. Preserve existing configuration and user data when updating.

## 1.1.1

- Fixed first-run setup being skipped by an empty, incomplete, or invalid installation TOML. Successfully completed installations still skip setup.

### Compatibility

Windows x64; D2RLoader PluginSDK 0.4.0 / Plugin ABI 4. Existing native layout checks and previously documented testing limits remain applicable. This maintenance build has not been retested in-game.
