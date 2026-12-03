# Amalgam v0.10.1

- **No vignette** is now Amalgam's own patch: the speed/aim vignette checks in the timecycle code compare against a
  value that never matches (two one-byte edits, still switchable live).
- **No dark edges** is now Amalgam's own patch: the five edge-gradient loads read Amalgam's own neutral constants.
- No depth of field, no lens flare and skip intro logos still use VI-Patch's byte sequences (credited; permission
  asked in ZiZc3/VI-Patch#156) until Amalgam's own versions replace them.

Tested on the console: both effects gone in play, and both toggle live from Settings → Graphics.

## File

`install/payload/amalgam.elf`  SHA-256 `df27115e1f59f190f9a2178616064c612a56b07b61d312980d2b92e7350299d9`
