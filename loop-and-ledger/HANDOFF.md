# Hand-over: Loop & Ledger

State on 30 December 2026. Written by the cloud session that built the game, for the Claude Code session on your PC.

## Start here (on the PC)

1. Unzip this folder somewhere permanent and open Claude Code in it.
2. Give it this first message:

> Read HANDOFF.md and CLAUDE.md. Set up the MSYS2 UCRT64 compiler if it's missing, build the game and the test harness, and run the quick tests. Then start the game and work through "Not tested yet" with me, beginning with speed on this CPU and sound. After that, build the planned features in the order HANDOFF.md gives, showing me the "decide first" choices before you start each one. Do the research first, from primary sources, and don't open OpenRCT2's code.

The game can be played straight away: run `build/LoopAndLedger.exe`. The compiler is only needed to change it. Set-up commands are at the top of `build.sh`; that route has not been tried on a real Windows machine yet.

## What it is

A complete, playable theme-park sim: 3 scenarios and a sandbox, 10 flat rides, 3 kinds of roller coaster with a track designer and 5 ready-made layouts, stalls, guests with needs, staff, breakdowns, weather, a ledger, saves, and generated sound. It is about 3,000 dense lines of C (plus two embedded fonts) with no engine and no libraries beyond Windows itself. The name, art, maps, rides and formulas are original. No RollerCoaster Tycoon or OpenRCT2 code, data or formulas were used.

Choices already made with the user: 3D world with a classic high-angle camera; drawn by the CPU; plain C and a single .exe; no Unreal; GPU ray tracing and weather as an optional later mode; study how OpenRCT2 plays and its public docs, then write our own version of what we like, without opening its code.

## What was checked

Three rounds of review, each by fresh reviewers who had to reproduce a bug by running code. Round 2 confirmed 41 problems and round 3 found 8 more, some caused by the round 2 fixes. All are fixed. The round 3 fixes were tested but not reviewed again. `audit` and `audit2` hold regression checks for most of them.

Results on the final code:

| Check | Result |
|---|---|
| `audit`, `audit2` | 0 failures |
| `designs`: 5 ready-made coasters, 4 rotations | 0 problems |
| `phys`: formulas against textbook results, every flat ride through full cycles | 0 failures |
| `save`: save, load, run 4,000 steps, compare | 0 bytes differ; a damaged file is refused |
| `auto`: "Finish for me" on 300 random half-built tracks | 188 finished as closed circuits, and 112 it gave up on. Of the 188, trains get round 123 without changes; the other 65 still need the player to fix a spot. A good thing to improve |
| `cache`: 292 edits, quick redraw against full redraw | 0 pictures differ |
| `soak`: a full park run for 28 park years | 0 rules broken |
| `bot`: automatic players | won in months 7 of 12, 9 of 18, 11 of 24 |
| `fuzz`: 732 random clicks and keys with memory checking, 217 with thread checking | 0 errors |
| `audit2` with memory checking | 0 errors |
| Windows .exe under Wine: start, build, autosave, two scenarios, close | worked |
| A save made by the preview .exe | opens in the final one |

## Not tested yet

- **A real Windows PC.** The .exe has only run under Wine on Linux.
- **Speed on the target PC.** Every time below comes from a shared 4-core cloud machine.
- **Sound.** The cloud machine has no sound device. The mixer's output was checked as numbers only; nobody has heard it.
- Two copies of the game open at once. They share the same autosaves, so the last one to save wins.
- High-DPI scaling, several monitors, monitor unplugging, sleep and resume, fast refresh rates.
- Whether it's fun. Automatic players still win all three scenarios with time to spare (months 7, 9 and 11 of 12, 18 and 24), even though a goal must now hold for three month ends in a row. The scenarios may be too easy. No person has played it through.

## Speed measured in the cloud

Full park: 64 rides, 2,500 guests, 4 threads on a shared 4-core cloud machine, nothing else running. Milliseconds per frame; 60 frames a second needs 16.7 or less.

| | 1920x1080 | 2560x1440 | 3840x2160 |
|---|---|---|---|
| Standing still | 6.0 | 9.5 | 14.4 |
| Moving the view | 5.3 | 10.7 | 14.0 |
| Turning the view | 17 to 21 | 33 to 38 | 58 to 64 |
| Zooming | 21 | 35 | 68 |
| Building something | 17 | 22 | 30 |

The simulation takes 0.05 ms per step (0.16 at worst), and there are 32 steps a second at normal speed. **Turning and zooming are the weak spot**: the whole picture is redrawn, so they miss 60 frames a second here, badly at 4K. Measure those first on the PC. Results vary by a few milliseconds between runs. F3 shows live numbers in the game.

## Honest notes on the physics

- Every flat ride except Hollow Manor runs on a force model: pendulum, motor and counterweight, free fall with eddy brakes, swinging chairs, a wheel with uneven load, spinning pots, colliding cars. Hollow Manor is a dark ride and only runs on a timer.
- Coasters integrate gravity along the real track shape for each car, with rolling loss that depends on wheel load, plus air drag.
- **Masses, motor torques, friction and drag values are design choices, not measured data.** They were picked to look and feel plausible.
- Tests compare the maths with textbook results (pendulum period, free-fall speed, energy balance). They don't prove a match with any real ride.
- ASTM F2291, the ride-design standard with acceleration limits, is paid and was not read. The g limits in the game are therefore not from it.
- Ratings come from each ride's simulated test run plus a fixed "appeal" number for theme and looks.

## Known limits

- No tunnels yet: track can't go underground. This is the next planned feature, below.
- Trains need block brakes that really work to run more than one at a time. The game tests each block and says so when one can't hold a train.
- Saves from older builds are refused when the save version changes (now 3).
- The .exe is unsigned, so SmartScreen may warn.
- Research notes in `docs/research/` rest mostly on search summaries, because the cloud network blocked most sites. Each claim is labelled. The `bench-` folders beside them hold the small test programs and results they cite. Re-check a source before relying on it.

## Next: underground track (asked for by the user, not started)

Let coasters dive into the ground and come back out. Do this before the GPU mode: it changes the world, saves and models, which a second renderer would then have to follow.

**What the player should get**
- Track can go below the surface, on flat land or into a hillside. An entrance with a stone or timber portal appears by itself wherever the track crosses the surface.
- Paths, rides, stalls and scenery can stand on top, as long as there is enough earth between.
- Digging costs extra for each underground piece.
- While building or inspecting a coaster, its buried track shows through the ground. Otherwise it stays hidden.
- Tunnels add thrill (darkness, surprise) through the "appeal" part of the rating. The forces stay purely physical.
- The train sounds muffled underground.

**Where the code has to change** (from reading it, nothing tried yet)
1. `piece_blocked` in `track.c` refuses any cell whose low point is under the surface ("The ground is in the way"). Split it into three cases: above ground as now; fully buried, with a minimum cover of earth; and crossing the surface, which needs a portal and a clear tile. Keep the edge, water, gate and track-to-track rules.
2. `track_low_over` gives the lowest track over a tile, and paths, rides and scenery use it for headroom. Buried track must not count there, or nothing could be built on top of a tunnel.
3. `land_set` in `sim.c` must refuse to dig into a tunnel or thin its cover too far.
4. Depth: normal land sits about 4 steps above zero, and `world_valid` refuses track heights below 0. Decide how deep tunnels may go. Going below zero also means a lower edge to the visible block of land.
5. `mesh_chunk` in `mesh.c` draws the ground. Tiles with a portal need a hole and a sloped cutting. Edits must call `mark(x,z)` so the cached picture and shadows are redrawn; the `cache` test catches misses.
6. Supports are already skipped where track is close to or under the ground. Buried track needs no rails or trains drawn except in the see-through view.
7. `chain_auto`, "Finish for me", `track_vet` and `coaster_score` should work underground, because they follow the track's shape. Check that rather than assume it.
8. If a field is added to `World` or `Piece`, or the meaning of a height changes, raise `SAVEVER`.

**Decide first, and show the user:** maximum depth, minimum cover, price, and how the see-through view looks. A quick mock-up picture is better than a description.

**Tests to add:** a tunnel under a path with guests walking over it; a hillside tunnel; digging refused above a tunnel; removing a coaster closes the holes; save and load; incremental picture equals a full redraw; one ready-made coaster with a tunnel. The coaster physics tests must give the same results as before for track above ground.

**Keep it original:** design the portals, prices and rules from scratch. Don't open OpenRCT2 code; its public docs are fine (they mention an underground view and a see-through cut-away view; read those pages on the PC first).

## Then: four features the user chose on 30 December 2026 (not started)

Order: underground track with **see inside**, then **force graph**, **saved coasters**, **inspections**, then the GPU mode. The pointers below come from reading the code. Nothing has been tried.

**1. See inside** (build it together with tunnels, which need it)
- A view button and a key: fade trees and scenery, fade rides, or cut away the ground. Building and clicking still work while something is faded.
- It is a way of viewing, not part of the park: keep it in `G`, not in `World`, so saves and the simulation don't change.
- The still picture is cached in tiles. Switching a view must redraw everything (`view_invalidate` and `shadow_invalidate`). The renderer has no true transparency, so try skipping objects or a dot pattern first, and measure the cost.
- Test: `cache` with each view on, and switching back gives exactly the first picture.

**2. Force and speed graph**
- Under the coaster builder and in the ride panel: speed, up-and-down g and sideways g along the track. Pointing at the graph marks the spot on the track, and a dot follows the train.
- `track_run_from` in `track.c` already works these numbers out at every step for front, middle and back seats, then keeps only the extremes. Record them against distance into a fixed array instead of computing anything twice.
- Draw comfort bands using the game's own rating thresholds in `coaster_score`. Don't call them safety limits: they aren't from ASTM F2291 or any other standard.
- Test: the graph's highest and lowest values equal the panel's "Forces" line.

**3. Save your own coasters**
- "Save this design" on a finished coaster: name, picture, price, ratings. Saved designs appear under the ready-made ones and can be turned, placed, renamed and deleted.
- Save the `Piece` list relative to the station, not the short text code: the code is a one-way recipe and can't describe every hand-built track. `DCache` and `design_at` already place a layout in this form.
- One small file per design in its own folder beside the saves, with a version and checksum. Check every number on loading, as `world_valid` does, because people will swap these files.
- A design needs the same clearance rules when placed, including tunnels, and must say why it doesn't fit. Its coaster type must be unlocked.
- Test: save, place in all 4 rotations, and get the same length, forces and ratings; damaged files are refused.

**4. Planned inspections**
- Each ride gets a setting: never, monthly, every 2 weeks or weekly. When it's due, a free mechanic walks over. The ride finishes its cycle, pauses for a short check, then reopens.
- Today `wear` rises with every run, breakdowns become possible above 8 and more likely with age (`reliab`), and a repair resets `wear`. An inspection should reset `wear` too, but without the loss of reliability that a repair brings.
- Broken rides always come before inspections. Guests must not board during a check, and must leave the queue only if it drags on.
- New fields on `Ride` mean a new `SAVEVER`.
- Balance it: run the automatic players with and without inspections. It should pay off for busy rides and waste wages on quiet ones.
- Test: a ride with trains out on the track, a mechanic who can't reach it, a mechanic let go halfway, and closing or removing the ride during a check.

## Later: optional GPU mode (not started)

The user wants ray tracing and weather effects from the graphics card as an option. The CPU renderer stays the default and must keep working with no GPU. A suggested order:

1. **Research first**, from primary sources: the Vulkan specification and NVIDIA's documentation for ray queries versus ray-tracing pipelines, and whether Direct3D 12 would be simpler. The local session has open web access; the cloud one did not.
2. Load the graphics library at run time, so the .exe still starts on a PC without it.
3. Draw the same `Mesh` data through the GPU with plain lighting, and compare with the CPU picture.
4. Add ray-traced shadows, then ambient light and reflections on water and wet paths.
5. Add weather: rain, splashes, fog, lightning.
6. Measure every step on this PC, and keep the setting off by default until it is stable.

The simulation knows nothing about drawing, so none of this should touch `World`, saves or physics.

## Ideas not chosen yet

The user agreed on 30 December 2026: study how OpenRCT2 plays, its public docs and feature lists, then write our own version of what we like. Its code stays closed. The user picked four, planned above. Ask before building any of these.

**Seen in OpenRCT2's public material.** This comes from search summaries of its docs, changelog and release posts. The pages themselves could not be opened from the cloud. Read them on the PC first: docs.openrct2.io, openrct2.io/download/changelog and openrct2.org/features.

| Idea | Our version could be |
|---|---|
| Place designs higher or lower | Raise or lower a ready-made coaster before placing it |
| New staff start working without being placed by hand | A "Hire" button that sends them where they are most needed |
| Recolour the ground | A land-paint tool: grass, sand, stone |
| Bigger limits | Larger maps and more guests, once speed on the PC is known |
| Co-operative multiplayer | Possible, because the simulation is repeatable, but a big job. Not soon |

**Our own suggestions, not taken from OpenRCT2**

| Idea | Why |
|---|---|
| Colour maps for litter, hunger, queues and mood | Shows at a glance where the park needs work |
| Ride a coaster in first person | The world is already 3D. Needs a perspective camera, which the renderer doesn't have |
| Undo for paths, land and scenery | Only coaster track can be undone today |
| Harder goals and more scenarios | The automatic players win with months to spare |

## Files

`CLAUDE.md` has the code map, the rules and the test list. `README.md` is the player's guide. `licenses/` covers the two fonts (Rubik and Lilita One, SIL Open Font License).
