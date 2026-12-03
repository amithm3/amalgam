# Amalgam v0.10.2

- **No depth of field** is now Amalgam's own patch: the depth-of-field setup always takes the game's own "off" path
  (one byte, `je` → `jmp`). It builds and installs cleanly; the visual check in play was inconclusive, so report it
  if the background blur is still there with the option on.
- **Weather fix** is now HSgod's (GTA VI FPS Unlocker, GPL-3.0): the broken 01.002.001 calendar forecast is skipped
  so the regional dynamic weather cycle runs. It replaces the 7-site cycle patch inherited from gk.
- Credits now also list the people HSgod credits (illusionyy, Eizovoid, Criminai, OverkillLabs3, armanate).
- No lens flare and skip intro logos still use VI-Patch's byte sequences, credited, while ZiZc3's answer to
  ZiZc3/VI-Patch#156 is pending.

## File

`install/payload/amalgam.elf`  SHA-256 `02e296b54b2580de8d4d403f23f7a75c4d6fd0b9bbaa51209b9b92475c284a37`
