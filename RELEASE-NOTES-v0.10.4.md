# Amalgam v0.10.4

- **30 → 60 no longer crashes the game at start.** With the 30 → 60 target, earlier versions wrote a 30 FPS cap into
  the game's launch-time code, a path gk never used, and GTA VI crashed while loading. The game now always starts
  on gk's tested 40 FPS launch path, and Amalgam switches to 30 → 60 live as soon as gameplay begins.
- **Weather fix now complete.** v0.10.2 and v0.10.3 only had the first part of HSgod's "Dynamic weather" (skip the
  broken calendar forecast), which left the region's sunny cycle list. The fix now also lets the weather cycle pick
  from all 181 of the game's cycles, so rain, clouds, fog and storms return (HSgod; same bytes as ps5-mvfg's
  "Dynamic weather").
- **Named processes:** Amalgam's processes show as `Amalgam`, `Amalgam-boot` and `Amalgam-fg` instead of the
  loader's generic `payload.elf`.
- **ViceTuner guard:** like the separate FPS Unlocker, a running ViceTuner now stops Amalgam from patching the game
  (both patch the same functions).

Tested on a base PS5: 30 → 60 and the weather fix in play.

## File

`install/payload/amalgam.elf`  SHA-256 `7110a9d7d0923621829cdb06ceda1da1c031b802bab30ae2983cf1ed89ac9039`
