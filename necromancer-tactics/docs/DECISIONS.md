# Decisions

Each entry: date, decision, reason. Newest at the bottom.

## 2026-11-25: Project lives in `necromancer-tactics/` for now

- **Decision:** Keep all project files inside the `necromancer-tactics/`
  subdirectory of `adamlee117097/apps`, on branch `claude/new-session-jfevon`.
- **Reason:** The session was started against `adamlee117097/apps`, whose root
  is an existing Pixlet apps repository with its own `README.md`, `.gitignore`
  and CI. Writing the game's files at the root would overwrite those. A
  subdirectory touches nothing that exists and can be moved to a dedicated
  repository later.
- **Status:** Confirmed. Adam kept this location at GATE 1 (see below).

## 2026-11-25: Separate cloud environment for research

- **Decision:** Created a personal Claude Code cloud environment
  `necromancer-tactics` that allows `www.apple.com`, `support.apple.com`,
  `docs.godotengine.org`, `godotengine.org`, `docs.unity3d.com`, `unity.com`.
- **Reason:** The default environment blocked these hosts, and the brief
  requires primary sources. Adam approved it on the approval prompt.

## 2026-11-25: GATE 1 approved

Adam's words: "I'll go with your recommendations and I don't have a developer
account."

- **Engine:** native Swift. SwiftUI for menus, HUD and fold layouts; SpriteKit
  for the map; game rules in a pure Swift package tested on Linux.
  Reason: the iPhone Duo fold APIs are first-party only, iOS 27 support is
  certain, and Linux work carries over unchanged. Full reasoning in
  RESEARCH.md section 8.
- **Build pipeline:** Xcode 27.2 on macOS Tahoe 26.6 or later; iPhone Duo on
  iOS 27.2 or later.
- **Apple account:** Adam has no developer account. Plan: sign in to Xcode with
  a free Apple Account (Personal Team) when on the Mac. Installs expire after 7
  days. The paid program is deferred until TestFlight or release is wanted.
- **Repository:** stays in `necromancer-tactics/` inside `adamlee117097/apps`
  (the provisional choice, which Adam did not change).
- **Reference-game research:** left at its current level. Adam did not ask for
  more; it can be revisited.

## 2026-11-25: GATE 2, items from brief section 3.5

Adam's words: "I would say it's a hybrid structure. I would like to eventually
App Store release it. And let's use the Google image generation to make
sprites. And we'll workshop the final title."

- **Campaign structure:** hybrid. A fixed three-act spine with hand-made key
  battles, and generated raids between them. Built linear first.
- **Release:** eventual App Store release. Consequences: the paid Apple
  Developer Program ($99 per year) will be needed before TestFlight or
  submission; all art and audio must be cleared for commercial use; App Store
  screenshots for both iPhone Duo displays will be needed.
- **Art:** sprites made with Google's image generation. Not yet researched, and
  to be done from primary sources before any art is produced: which Google
  product and model, its terms for commercial use of generated images, any
  watermarking or disclosure requirements, App Store rules on generated
  content, and how to keep a consistent style and get transparent sprite
  sheets out of it. The choice between pixel art and high-resolution 2D is
  still open and should follow the display measurements on the Mac
  (RESEARCH.md 6.1, 6.2).
  Adam, later the same day: "The api and accounts are in memory of grave wrate",
  meaning the setup used for his Gravewright project. Not reachable from the
  cloud session; to be read on his computer.
- **Title:** to be workshopped. "Necromancer Tactics" stays as the working
  title.

## 2026-11-25: GDD section 13 items 5 to 12, decided

Adam's words: "I definitely think there should be a miss or a hit chances,
like Fire Emblem. Yes to holy damage. Yes to corpse piles. Yes to number 5. I
would say yes to everything."

- **Combat has hit chances.** This reverses the draft's no-randomness proposal.
  Implemented as: chance to hit = Hit − Avoid, ±15 for type matchup, −10 for a
  defender on rough ground; one honest roll, the displayed number is the real
  chance.
- **Critical hits are included** (double damage, 0 to 10 percent by unit).
  Adam named misses and hit chances; criticals were part of the same question
  and of the Fire Emblem model he pointed to, so Claude included them. They can
  be removed by setting Crit to 0 in `units.json`. To confirm with Adam.
- **Rolls are seeded and saved.** The random state is part of `GameState`, so
  the rules stay deterministic and testable, and a reloaded save repeats the
  same roll for the same action.
- Promotion lines are the overlord's own ranks.
- A unit killed by Holy damage leaves no corpse.
- Corpse piles: yes. Dismiss: yes. Consecration lasts until its cleric dies:
  yes. Outer display scrolls: yes. Slice line-up: as proposed.

## 2026-11-25: Rules module structure

- The rules live in a Swift package, `NecroRules`, importing only Foundation.
- The unit type is named `BattleUnit`, because Foundation already defines a
  type called `Unit` and the clash breaks any file that imports both.
- Battle state is one `Codable` value (`GameState`); encoding it is the save
  file. Saves work mid-phase, including a half-finished move.
- Units, the type chart, rule constants and maps are JSON resources inside the
  package.
- Tests use Swift Testing, which ships with the toolchain on Linux and macOS.
- The cloud environment also allows `download.swift.org`, to install Swift.

## 2026-11-25: The Mac

Adam's words: "The Mac Mini I have has the 4th generation of Apple Silicon, and
it has 16 gigabytes of RAM." He also showed an Apple order record: a Mac mini
picked up on 1 July 2025 for $599.

- Read as the Mac mini (2024) with an M4 and 16 GB. Inference from the price:
  the base model with a 256 GB drive.
- Apple lists it as compatible with macOS Tahoe 26 and macOS 27, and Xcode 27.2
  runs on either. Sources: `MAC_SETUP.md` section 1.
- Still unknown until checked on the Mac: installed macOS version, drive size,
  free space.

## 2026-11-26: Independent review, and what it changed

Adam switched the session to its most thorough mode. Claude ran an independent
review of the work so far with separate agents: a citation audit of
`RESEARCH.md`, a code review of `NecroRules`, and new research on the Mac. The
account's usage limit stopped the agents part-way, so some of the planned
checks were done by Claude with scripts instead. What ran and what did not is
in `STATUS.md`.

Facts that changed:

- **Game Center needs the paid program.** Apple's capability table gives it to
  program members only. It is deferred; saves stay on the device.
- **Unity does recognise iPhone Duo** as a device (release notes of 3 November
  2026). It still has no hinge or fold-layout support, so the engine decision
  stands.
- **The open phone can be turned to portrait**, and Apple's statements on
  locking orientation conflict. A layout for that pose is not designed yet.
- **The simulator cannot send two-finger gestures or Pencil input** in Xcode
  27.2. The folded view's whole-map overview therefore also gets a button.

Rule decisions Claude made while fixing review findings. Each is small and
reversible, and **each needs Adam's confirmation**:

- **Undo covers only the latest move**, and only until another order is given.
  Before, a moved unit could be put back after other units had acted on the
  strength of its position (and two units could end up on one tile).
- **Mend and Heal may target the overlord.** The design text said "an undead";
  the code allowed any ally. Kept as any ally, since the overlord is the fail
  state and has no other healing.
- **Dismiss is for the player only.**
- **Ability ranges mean "up to"** (burn within 2, consecrate within 2).
- **Consecration cannot target a wall** and skips walls and water.
- **A raised unit keeps the identity it had before it fell.**

Engineering decisions:

- Saves carry a format version and are validated on load.
- The resource folder is `Data`, not `Resources`. A reviewer measured on Linux
  that Foundation treats a folder named `Resources` as a bundle layout marker,
  and found reports (not opened first-hand) that Xcode fails to sign such a
  bundle. Unconfirmed on a Mac; the rename costs nothing.
- Enemy AI weights live in `rules.json`.
- Maps are checked for exactly one overlord, at least one enemy, and starting
  undead within the cap.
- The cloud environment also allows `ai.google.dev`, `policies.google.com` and
  `aistudio.google.com`, for research on Google's image generation that has not
  been done yet.

## 2026-11-26: Second review round

Adam reset the usage limits, and three independent reviewers read
`MAC_SETUP.md` and `ART_PIPELINE.md` against their sources. What changed:

- **Fold prototype layout.** The map goes in an overlay arrangement as the
  secondary view, with the controls as primary. The earlier plan (map as the
  primary of a split arrangement) would have halved the map on the flat
  display.
- **Order of the in-person steps.** Claude Code is installed first; the phone is
  updated before it is paired; connecting Claude Code to Xcode and setting up
  signing are now explicit steps.
- **Art.** Google states that its image models cannot produce transparent
  backgrounds, and documents style references only for its dearest model. The
  trial therefore runs on two models. Apple's rules on disturbing content and
  on store imagery are wider than first reported: the art direction is
  stylised, not realistic, with corpse markers that read as game pieces. The
  expected age rating is 13+ (inference).
- **Pinch in the simulator** is possible with a trackpad, not with a mouse. The
  folded view keeps both the pinch and an Overview button.

## 2026-11-26: Updated brief

Adam sent a new version of the brief. It adds three necromancy reference games,
a summary of player feedback, and seven design principles marked
non-negotiable. The brief is now kept in the repository as `docs/BRIEF.md`.

- The project was not restarted. The additions were applied to the existing
  work: RESEARCH.md 7.4 and 7.5, and GDD.md 2.1 and 14.
- The design was checked against each principle (GDD.md 14). It holds on two,
  passes weakly on one, and falls short on four: command caps too small for an
  army, no scaling for most raised units, no auto-control for large armies, and
  no system by which the world reacts.
- Changes are proposed, not made: larger caps, overlord-level scaling for all
  undead, a Dominion aura around the overlord, group orders, and a Notoriety
  score. **They await Adam's review.** No code was changed.

## 2026-11-26: The overlord hits hardest, once levelled up

Claude had proposed that the overlord deal no more damage than the player's best
ordinary unit, to keep the army the main source of power. Adam's words: "I
disagree. I feel like the Overlord should hit the hardest than any of his
minions." Claude first applied that from the start of the game. Adam then
clarified: "But that's like after he's really leveled up, though."

- **Decision:** the overlord starts modest and grows into the hardest-hitting
  piece on the player's side.
- **Proposed curve** (GDD 14.1): Might 10 at level 1; level with his best
  minions around levels 5 and 6; clearly above them from the promotion at
  level 7. The level 7 threshold is Claude's proposal, to be confirmed.
- **Code:** the level 1 overlord is back to Might 10, as before. The rules have
  no overlord levels yet, so the curve is design only. The change made and
  reverted the same day left the data and the 112 tests as they were.
- **Principle 1** (the army is the main source of power) is kept by counting the
  army as a whole. Detail in GDD 14.1.

## 2026-11-26: Three references, and reading about them on Wikipedia

Adam shared a painted armoured dark lord, then the anime *Overlord* ("Also draw
some inspiration from this anime"), then: "Also solo leveling" and "Read about
them on wiki pedia".

- `en.wikipedia.org` was added to the cloud environment's allowed hosts, with
  Adam's approval, so the pages could be read.
- Three Wikipedia pages were read. What they say is in `RESEARCH.md` 7.6, with
  30 quotations checked by script. Wikipedia is a secondary source; it is used
  only to describe the fiction.
- The first write-up of *Overlord* (GDD 15, earlier the same day) rested on
  Claude's recollection. It has been redone: each point is now marked as found
  on Wikipedia or as unverified recollection. Three points remain unverified.
- **Rule for all three references:** ideas and mood only. No names, characters,
  places, plot, terms or designs. No reference image is stored in the
  repository or given to an image generator, and no source is named in a
  prompt.
- **Proposed, not decided** (GDD 15): lieutenants posted to the keep and to
  vassal villages; Fear and Fealty; lieutenant initiative; last requests; ranks
  for undead, earned by kills and kept through being raised again; the player
  naming raised heroes; a muster screen after battle; one shared mark on all
  raised units. Ranks give no Might, so Adam's decision on the overlord's
  strength is unaffected. No code was changed.

## 2026-11-26: A fourth reference, Undead Horde

Adam sent the App Store page of *Undead Horde*, a real-time necromancer game by
another studio. `apps.apple.com` was added to the allowed hosts, with his
approval, to read it. Findings are in `RESEARCH.md` 7.7 (14 quotations checked
by script) and what the design takes from them is in GDD 15.3: every enemy must
have a raised form; large armies make group orders necessary; routes for the
whole army are at least two tiles wide. Nothing was decided. Three questions
were added to GDD 15.7.

## 2026-11-26: Enemy AI review, and one rule changed

The review agent for the enemy AI, started earlier in the day and cut off by
the usage limit, finished after the limit was reset. It reported eight
problems. Claude reproduced nine failing tests from them and fixed each. No
second agent checked the findings; the tests are the check.

- **AI changes** (GDD section 10): a unit never ends its turn idle with a
  target in range; units walk round their own allies; the cleric and the
  pyromancer weigh the danger of the tile they end on; fire users act before
  clerics and do not burn blessed ground while a body lies open; the group
  attack on the overlord is called from an estimated chance of 35% or more, not
  from summed damage; a unit already in position does not move before acting.
- **Rule changed, awaiting Adam's confirmation:** a cleric holds two blessed
  areas. When it casts a third, an area with no body on it now lapses first;
  before, the oldest always did. Without this a cleric could be stuck holding a
  blessing on empty ground. To restore the old rule, change
  `areasThatWouldLapse` in `Engine.swift`.
- **Effect on difficulty:** against the scripted test player the slice went
  from 810 wins in 1,000 to 597. The enemy's pyromancer now burns a body in
  about half of all battles, up from about a quarter.
- New data in `rules.json`: `overlordAssaultMinChance`, `exposureDamage`,
  `exposureDeath`.
- Tests: 124, up from 112. A measuring run is built into the tests
  (`NECRO_SWEEP=1000 swift test --filter BattlesEndTests`).

## 2026-12-13: Second research round

- Adam asked for more research. Findings are in `RESEARCH.md` section 9. Every
  quotation there is checked by script against the page it cites.
- **No decision was changed.** Engine, rules and the vertical slice stand.
- **New caution, flagged and not decided:** three campaign proposals have
  enemies that change in response to earlier events (GDD 14.6 "The enemy
  adapts" and "Factions remember", and the rival undead lord in 15.2). A
  United States patent covers a pattern of that kind (`RESEARCH.md` 9.4, first
  claim read first-hand). They should go to a patent lawyer before a paid
  release builds them. None is in the vertical slice. This is not legal
  advice.
- **Working assumptions for the release, not yet decisions:** age rating 13+;
  no analytics and no third-party code, so the privacy label can say no data
  is collected; store pictures without gore; iPhone Duo screenshots supplied.
- **Xcode:** stay on 27.2 until 27.3 is final, then prefer 27.3 for its
  scripted hinge control in tests.
- `patents.google.com` was added to the cloud environment's allowed hosts,
  with Adam's approval, to read the patent.

## Gates

| Gate | Status | Date | Outcome |
|---|---|---|---|
| GATE 1: engine, build pipeline, feature feasibility | Approved | 2026-11-25 | Native Swift: SwiftUI + SpriteKit, rules in a pure Swift package |
| GATE 2: GDD review, items in brief 3.5 | Resolved | 2026-11-25 | Hybrid campaign, App Store release, AI-generated sprites, title to be workshopped, hit chances in combat |
| GATE 3: vertical slice played on device | Not reached | | |
