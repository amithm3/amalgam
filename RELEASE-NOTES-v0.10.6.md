# Amalgam v0.10.6

- **Relaunch without restart.** Close GTA VI and start it again: Amalgam patches the new session and frame generation
  comes back, without a console restart. gk's one-session-per-boot limit is now a setting (web UI: Relaunch without
  restart, on by default; `multi_session=0` restores it) in case a console powers off on close (see the README).
- **60 Hz displays get frame generation.** Without HDMI 120 Hz, earlier versions left frame generation off. Now the
  game keeps its own 30 FPS timing and Amalgam fills the 60 Hz signal with generated frames: 30 → 60, LPZ
  Framegen's original method. 40 → 80 still needs 120 Hz; on a 60 Hz display the target stays at 30 → 60.
- **Frame generation no longer stays off after a stale focus reading.** Before starting, Amalgam checks that GTA VI is
  the app in focus. gk checked once, so opening the PS5 Settings just before the game could leave frame generation off
  for the whole session. Amalgam now checks every 2 s for up to 2 minutes.
- **Clearer notification when frame generation can't start.** Instead of "third buffer missing", Amalgam now says why
  its launch patches weren't applied, as soon as it knows:
  - "game version not supported (needs GTA VI 01.002.001)"
  - "loaded too late. Close GTA VI, load Amalgam, then start the game"
  - "another patcher (FPS Unlocker, ViceTuner, VI-Patch, patch XML) changed the game first. Load Amalgam alone"
  - "the game did not finish loading in time" / "a launch patch failed"
  - "GTA VI closed before frame generation could start"
  The same reason appears in the web UI's status and in `/data/lpz/auto.txt`.

Tested on a base PS5: 30 → 60 on a 60 Hz output, 40 → 80 on 120 Hz, and two game sessions in one boot.

## File

`install/payload/amalgam.elf`  SHA-256 `1090cdc4033a7cfd6c673b8903ce14490814a0823955a61c34c24b6fe0cce6c5`
