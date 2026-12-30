# Crowd simulation and pathfinding for a theme-park management game

Labels on every claim:
- **[search summary only]**: taken from a search engine's summary or excerpt. The page itself was NOT opened.
- **[measured here]**: benchmark run for these notes on 2026-12-30.
- **[read in full]**: not used. Four hosts were tried (gameaipro.com, grail.cs.washington.edu, redblobgames.com, factorio.com), all were blocked, and no external source was read in full.

Target changed during the work from a browser game to a native 64-bit Windows .exe in C. C figures are the ones to use. Node 22 figures are kept for comparison.

**Benchmark setup [measured here].** C: gcc 13.3 `-O2`, one thread, Linux. Node: v22.24.0. CPU: virtualised Intel Xeon at 2.10 GHz, 4 shared cores. Not run on Windows or on the user's PC. "Paths" maps are generated footpath networks, about 29% of tiles walkable (C: 1,160 tiles at 64x64, 4,795 at 128x128; Node used a different random map, 1,205 and 4,683). "Open" maps are fully walkable. All maps are 4-connected with a blocked border. 50 destinations. Scripts: `bench-sim/` (`sim.c`, `lib.mjs`, `path.mjs`, `extra.mjs`, `ticks.mjs`, `runticks.mjs`); this is scratch space and may be cleared.

## Which pathfinding approach suits many agents sharing few destinations, and how should live path edits be handled?

### Takeaway
Keep one distance map per destination over path tiles, and let guests step downhill. At this scale the maps are cheap enough (0.8 ms for 50 at 64x64, 3.2 ms at 128x128, in C) that rebuilding all of them after an edit is a sound first version. Sector tiling and hierarchical search solve larger problems than this one.

### Cited Findings

**Cost of one map or one search [measured here]** (median of 21 repeats in C, 15 in Node, microseconds) — local benchmark `sim.c`, `path.mjs`, `extra.mjs`

| Operation | C 64 paths | C 64 open | C 128 paths | C 128 open | Node 64 paths | Node 128 paths |
|---|---|---|---|---|---|---|
| BFS distance map | 14.9 | 19.9 | 63.8 | 72.9 | 22.4 | 70.7 |
| BFS + direction byte per tile | 18.3 | 26.7 | 74.3 | 95.8 | 38.5 | 176.8 |
| Dijkstra, binary heap, tile costs 1-3 | 44.8 | 234.7 | 200.6 | 1,040 | 83.4 | 285.0 |
| Dijkstra, bucket queue, tile costs 1-3 | 27.5 | 90.2 | 105.2 | 336.8 | 38.7 | 141.3 |
| A*, one agent to one of 50 goals | 3.1 | 1.65 | 8.5 | 4.1 | 5.9 | 18.1 |

- A* on the paths maps found routes averaging 45 tiles (64x64) and 87 tiles (128x128), expanding 85 and 208 nodes. All route lengths matched BFS. Bucket-queue and heap Dijkstra gave identical maps. — local benchmark
- Replanning every guest with A* after an edit, 5,000 guests, Node: 26.7 ms (64x64) and 64.7 ms (128x128). In C the same work is about 16 ms and 42 ms (5,000 x the measured per-search cost). — local benchmark, `extra.mjs` and `sim.c`

**Memory for 50 destinations [measured here]** — local benchmark, allocated sizes including the border

| | 64x64 | 128x128 |
|---|---|---|
| 16-bit distance per tile | 425 KiB | 1,650 KiB |
| 8-bit direction per tile | 213 KiB | 825 KiB |

**One path edit applied to all 50 maps [measured here]** (C, 400 random edits, unit costs, microseconds) — local benchmark `sim.c`

| Map | Repair after removal: median / p95 / max | Repair after addition: median / p95 / max | Full rebuild, median | Tiles changed per map on removal, median / mean |
|---|---|---|---|---|
| 64 paths | 42 / 243 / 378 | 9 / 46 / 70 | 788 | 12.7 / 21.6 |
| 128 paths | 29 / 330 / 2,965 | 6 / 66 / 556 | 3,220 | 6.8 / 21.2 |

- Repaired maps were compared with fresh BFS maps for 8 of the 50 goals after every edit: zero mismatches. The repair code covers unit costs only, not slope costs or one-way tiles.
- Repair method. Addition: set the new tile to (lowest neighbour + 1) and relax outward. Removal: find tiles whose every shortest-path support is gone, invalidate them, then refill from the rim with a small priority queue.

**Published approaches**
- Planet Coaster: potential/flow fields for a target of 10,000 guests; the question posed was whether a few hundred goals in a flow simulation could beat 10,000 individual A* paths. [search summary only] — [Game Developer deep dive](https://www.gamedeveloper.com/audio/game-design-deep-dive-creating-believable-crowds-in-i-planet-coaster-i-), [talk slides](https://www.slideshare.net/slideshow/simulating-10000-guests-in-planet-coaster-owen-mc-carthy/101264455)
- Fields are computed per goal, and guests respond to a density and velocity field produced by all guests. [search summary only] — [Game Developer deep dive](https://www.gamedeveloper.com/audio/game-design-deep-dive-creating-believable-crowds-in-i-planet-coaster-i-)
- Supreme Commander 2 (Emerson, Game AI Pro ch. 23): cost, integration and flow fields; A* runs first over a graph of portals between map sectors; built flow fields are cached by portal window. The chapter argues for fields over single paths for crowds of hundreds to thousands. [search summary only] — [Game AI Pro chapter 23](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf)
- The 10x10 sector size often quoted for that system was found only in a third-party blog. [search summary only] — [Guzenfeld benchmark post](https://pavelguzenfeld.com/posts/game-pathfinding-algorithms-cpp23-benchmark/)
- HPA* (Botea, Müller, Schaeffer): up to 10 times faster than optimised A*, paths within 1% of optimal, using precomputed crossing costs for local clusters. [search summary only] — [review at AiGameDev](http://aigamedev.com/open/review/near-optimal-hierarchical-pathfinding/), [paper record](https://www.semanticscholar.org/paper/Near-Optimal-Hierarchical-Path-Finding-Botea-Mueller/b0f0432ba69e4d730b93a75e3d19c8e9d811efac)
- Factorio: the map's 32x32 chunks are reduced to abstract nodes; that coarse search guides the real tile search as a better heuristic and is resumable. [search summary only] — [Friday Facts 317](https://factorio.com/blog/post/fff-317)
- Incremental repair has a formal basis. Ramalingam and Reps's algorithm handles arbitrary graph changes. LPA*, which D* Lite builds on, recomputes only the values affected by a change. [search summary only] — [Ramalingam and Reps 1996](https://research.cs.wisc.edu/wpis/papers/jalg96.pdf), [Koenig and Likhachev, D* Lite](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf)
- Parkitect tracks which path tiles are interconnected by flood fill, recalculated only when a path is added or removed, to rule out unreachable targets before running a costlier search. [search summary only] — [Parkitect Devlog 77](https://themeparkitect.tumblr.com/post/136005228372/devlog-update-77)
- Banished does the same: flood fill labels connected regions and is rerun when a placed object could change access. [search summary only] — [Shining Rock, Tech Stuff 3](https://shiningrocksoftware.com/2013-04-29-tech-stuff-3-pathfinding/)

### Inferences

| Approach | Per-guest step | On edit | Quality | Fit here |
|---|---|---|---|---|
| Distance map per destination | O(1) read | O(destinations x tiles), or repair | Shortest | **Best**: destinations are few and shared |
| A* per guest | O(1) along a stored route | Every crossing route must be checked | Shortest | Usable, but stores routes and spikes on edits. Good for one-off targets such as a mechanic walking to a broken ride |
| Hierarchical (HPA*, sectors) | O(1) plus local refinement | Rebuild touched clusters | Near-optimal | Not needed at 128x128 or below |
| Local choice at junctions only | O(exits) | None | Guests get lost | Useful as flavour for wandering guests, not as the router |

- The deciding argument is choice, not walking. A guest comparing 50 attractions needs 50 distances. Maps supply them by array read; A* would need 50 searches, about 157 us per decision at 64x64 (50 x 3.1), against roughly 0.17 us measured for a full 50-way decision with maps.
- Suggested edit policy: mark maps dirty, merge all edits within a tick, then rebuild. A full rebuild fits one 16.7 ms frame even at 128x128. Add repair only if drag-painting paths on large maps shows up in profiling.
- Guests need no notification when a path changes. They read the updated map at the next tile. A guest on a deleted tile, or at an unreachable distance, needs an explicit "lost" state.
- A distance map already answers reachability, so a separate flood fill is unnecessary for mapped destinations.
- Slopes: use small integer costs and the bucket queue. It cost 1.6 to 1.8 times plain BFS on footpath maps, and the heap about 3 times.
- Bridges and tunnels mean several path pieces can share one tile. Give each path piece a node ID with four neighbour IDs, and index maps by node rather than by x,y. That also cuts memory: 50 maps x 1,160 nodes x 2 bytes is about 113 KiB. This layout was not benchmarked.
- One-way tiles, including queue entrances, need the search from the destination to follow reversed edges. Queue tiles should be walkable only toward their own ride.
- "Nearest toilet" or "nearest exit" needs one map seeded from all of them at once, at the cost of one BFS.
- Break ties by a per-guest hash among equal-distance neighbours; otherwise all guests hug the same side. This needs the distance map, not only a direction byte.

### Gaps
- No source was read in full. Emerson's figures for rebuild limits, memory and dirty sectors are unconfirmed.
- Repair with slope costs and one-way tiles is unmeasured.
- No published timing was found for Planet Coaster's flow solve.

## How should agent logic be kept cheap?

### Takeaway
Move every guest every tick and spread decisions evenly over many ticks. In C, 5,000 guests cost about 13 us per tick to move and 27 to 41 us including decisions spread over 64 ticks. Evaluating every guest every tick costs about 860 us.

### Cited Findings

**Per-tick cost [measured here]** (C, microseconds, shown as median / 99th percentile; each the median of 5 processes, 4,096 ticks each) — local benchmark `sim.c`, 64x64 paths

| Mode | 1,000 guests | 5,000 guests | 20,000 guests |
|---|---|---|---|
| Move only, reading the direction map | 2.7 / 4.3 | 13.4 / 27.7 | 54.4 / 95.2 |
| + every guest decides every tick | 169 / 239 | 863 / 1,450 | 3,482 / 6,200 |
| + decisions spread over 16 ticks | 13.2 / 28.2 | 66.4 / 124 | 273 / 415 |
| + decisions spread over 64 ticks | 5.4 / 19.9 | 40.9 / 70.2 | 108 / 201 |
| + all guests decide together every 64th tick | 2.7 / 168 | 21.2 / 912 | 54.2 / 3,446 |
| Spread over 64, + separation within a tile | 28.9 / 48.8 | 233 / 294 | 816 / 1,055 |
| Spread over 64, + one A* per decision | 10.6 / 27.0 | 53.0 / 84.3 | 219 / 303 |

- What the test does: moving advances progress along a tile edge, updates per-tile counts and computes x,y. A decision updates 6 needs and scores all 50 destinations on need, quality, distance, wait and price. Separation checks up to 8 guests on the same tile. The scoring is invented for the benchmark and is not taken from any game.
- 128x128 results were within noise for movement (5,000 guests: 13.8 us) and spread decisions (26.9 us). The range across processes at 64x64 was 26.6 to 42.9 us, so treat 5,000-guest spread figures as "about 27 to 41 us". A* per decision was dearer at 128x128 (125 us for 5,000). — local benchmark
- Node for comparison, 5,000 guests, 64x64: move 31 us, decide every tick 2,242 us, spread over 64 ticks 72 us, with separation 270 us. — local benchmark `ticks.mjs`
- Storing guests as separate arrays or as objects made no consistent difference at 5,000 guests in Node (72 against 56 us at 64x64; 54 against 60 us at 128x128). — local benchmark `ticks.mjs`

**Published techniques**
- Graham, Game AI Pro Online 2021: put time-based updates in a priority queue keyed by when each next needs to run, so each frame only inspects the front. Time-slicing reduces spikes but does not improve overall frame rate. [search summary only] — [Efficient, Event-Based Simulations](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter02_Efficient_Event_Based_Simulations.pdf)
- Factorio inserters sleep and are woken by the neighbouring object when its state changes; in one save about six in seven were idle and updates per second nearly doubled. [search summary only] — [Friday Facts 18](https://www.factorio.com/blog/post/fff-18), [Friday Facts 67](https://www.factorio.com/blog/post/fff-67)
- Factorio threads queue wake-up requests, and the main thread merges them in a fixed order to keep results deterministic. [search summary only] — [Friday Facts 364](https://www.factorio.com/blog/post/fff-364)
- Factorio 0.12 stopped treating items on belts as individual entities, improving cache locality. [search summary only] — [Friday Facts 82](https://www.factorio.com/blog/post/fff-82)
- Assassin's Creed Unity shows 10,000 crowd members with at most 40 full AIs and 120 high-resolution models; the rest are puppets or low-resolution meshes that are swapped as the player approaches. [search summary only] — [GDC 2015 talk, slide text](https://archive.org/stream/GDC2015Cournoyer/GDC2015-Cournoyer_djvu.txt), [GDC Vault](https://www.gdcvault.com/play/1022411/Massive-Crowd-on-Assassin-s)

### Inferences
- Spreading decisions saves total work only because each guest thinks less often. Its other benefit is flat frames: spread and all-at-once modes do the same decisions, but the p99 at 5,000 guests was 70 us against 912 us.
- A fixed 30 or 40 Hz simulation tick, separate from rendering with interpolation between ticks, suits this design. At 40 Hz, 64 ticks means one decision per guest every 1.6 s.
- Triggers for an immediate decision: arrival, leaving a ride, a destination closing, or a need crossing a threshold. Everything else can wait for the guest's slot.
- Guests on rides or in queues need no movement update. Put them to sleep with a wake tick, using buckets indexed by tick (a timing wheel), which avoids heap costs for short bounded delays.
- Level of detail should affect drawing and animation only. The player can inspect any guest, so needs, money and opinions should run identically on and off screen. The logic is cheap enough to allow this.
- Spatial lookup: per-tile linked lists (first guest per tile, next guest per guest), rebuilt each tick, serve as the spatial hash. They also support click-picking and litter or entertainer effects. With decisions spread out, separation was the largest cost (about 190 of 233 us at 5,000 guests), so run it for visible guests only, or give each guest a fixed sideways offset instead.
- Queues: a ring buffer of guest IDs per ride. Position comes from the guest's index and the queue path's length, so admitting riders moves the head index and nobody is pathfinding. Guests ease toward their slot for display.
- Congestion: use the per-tile count to slow walkers. Feeding it into map costs forces periodic rebuilds and risks oscillation, so leave it out at first.
- Use fixed-point positions and a seeded random generator if saves and replays must be deterministic.
- At these costs multithreading the guests is unnecessary. Rendering is the likelier bottleneck.

### Gaps
- Queue handling, sleeping guests and the timing wheel were reasoned about, not benchmarked.
- Real guest logic will be heavier than the test's scoring. Times on the user's Windows PC are unknown.
- Other jobs shared the machine for part of the run; some ranges span up to 2x.

## What have developers of large agent simulations published?

### Takeaway
The recurring lessons are to share route computation between agents, let idle things sleep, and spend detail only where the player looks. All of this comes from search summaries.

### Cited Findings
- Continuum Crowds (Treuille, Cooper, Popović, SIGGRAPH 2006): a dynamic potential field combines global navigation with moving obstacles, so no explicit collision avoidance is needed. [search summary only] — [ACM](https://dl.acm.org/doi/10.1145/1179352.1142008)
- Its simulation updates ran at 2 to 5 per second for thousands of agents on 2006 hardware. [search summary only, via a third-party copy of the paper] — [doczz copy](https://doczz.net/doc/3957689/continuum-crowds)
- Parkitect Devlog 194: a rework of guest AI code gave up to 15% better performance in busy parks; a stress test showed about 1,500 visible guests at 65 FPS; the worst case was zooming out to see the whole park. The developers saw multithreading as the main remaining gain, and hard in Unity. [search summary only] — [Parkitect Devlog 194](https://www.tumblr.com/themeparkitect/173903246387/devlog-update-194)
- Cities: Skylines II has no hard agent limit. Citizens choose routes by a combined cost of time, comfort, money and behaviour, whereas the first game picked destinations by straight-line distance. [search summary only] — [Colossal Order development diary 2](https://colossalorder.fi/?p=1597)
- SimCity's GlassBox engine was presented at GDC 2012 by Andrew Willmott. [search summary only] — [Giant Bomb](https://giantbomb.com/wiki/Concepts/GlassBox_Game_Engine)

### Inferences
- Continuum Crowds targets large open areas with dense crowds. Tile footpaths a few people wide gain little from it, and its cost recurs every update for every goal group.
- The first Cities: Skylines shows a pitfall to avoid: ranking destinations by straight-line distance. Path-distance maps remove the problem at no extra cost.
- Parkitect's zoomed-out worst case suggests budgeting for "every guest visible" when designing the renderer.

### Gaps
- GlassBox routing details could not be confirmed from a primary source. Fan and AI-generated pages were excluded.
- Grid sizes and group counts for the Continuum Crowds timings were not found.

## What have theme-park designers said publicly about guest behaviour and simulation trade-offs?

### Takeaway
Chris Sawyer accepted imperfect routing to keep thousands of guests running, and valued guests who decide for themselves. Frontier put crowd believability first, and players then asked for more understandable individuals.

### Cited Findings
- Sawyer named guest routing as probably his biggest programming challenge. His recursive route search worked well, but looking too far ahead could take seconds for one guest's decision, so he limited it to keep thousands of guests at a playable frame rate, accepting far from perfect routes. [search summary only] — [Atari Club Q&A part 2](https://medium.com/atari-club/chris-sawyer-q-a-with-game-developers-part-2-sebastian-mayer-651fac0a3e4c)
- Told that guests got lost, he noted that he had got lost in real parks too. [search summary only] — [same Q&A](https://medium.com/atari-club/chris-sawyer-q-a-with-game-developers-part-2-sebastian-mayer-651fac0a3e4c)
- He liked that guests are "uncontrollable" and decide from what they see and feel, and enjoyed a fairly primitive algorithm producing results that looked "human". [search summary only] — [Arcade Attack interview](https://www.arcadeattack.co.uk/chris-sawyer-interview/)
- He wanted a high frame rate together with a large, detailed view and enough trains, rides and guests to avoid feeling constricted. [search summary only] — [Atari Club interview](https://medium.com/atari-club/interview-with-rollercoaster-tycoons-creator-chris-sawyer-684a0efb0f13)
- Planet Coaster moved a group of guests as a single particle in the flow simulation. In prolonged head-on contact, guests shrink their collision radius to squeeze through. [search summary only] — [Game Developer deep dive](https://www.gamedeveloper.com/audio/game-design-deep-dive-creating-believable-crowds-in-i-planet-coaster-i-)
- A guest who stops to use a bench must leave the flow and rejoin it without visible glitches. [search summary only] — [Rodgers, Medium](https://medium.com/@nicholasRodgers/applied-matrix-maths-for-complex-locomotion-scenarios-in-planet-coaster-9b5743bd805c)
- Planet Coaster 2's lead designer said players wanted more detail in the guest simulation and more understanding of how guests act, which led to a mood system covering the whole visit. [search summary only; the summary did not say which interview] — [GameSkinny interview](https://www.gameskinny.com/tips/planet-coaster-2-interview-making-sim-games-and-improving-a-classic/) or [GamingBolt interview](https://gamingbolt.com/planet-coaster-2-interview-water-parks-coaster-customization-ps5-pro-enhancements-and-more)

### Inferences
- Sawyer's limit came from searching per guest. Shared distance maps remove that cost, so getting lost can be a design choice, for example only for guests without a map.
- Simple rules with visible reasons ("too expensive", "queue too long") matter more than deep AI. Store the reason code when a guest rejects a destination, so the interface can show it.
- Families or groups can share one decision and one route, with members offset around a leader. That fits theme parks and cuts work.

### Gaps
- Sources conflict on scale: the deep dive gives a 10,000-guest target, while a search summary of [Edge's 2016 feature](https://www.pressreader.com/australia/edge/20160915/282544427753277) says "a couple of thousand". A follow-up search did not find that wording, so do not cite it.
- Exact wording of the interviews was not checked against the original pages.
- Nothing usable was found from designers of Theme Park, Planet Zoo or RollerCoaster Tycoon World. Fan wikis and reverse-engineering write-ups were deliberately excluded.
