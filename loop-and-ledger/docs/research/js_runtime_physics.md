# Native C simulation: data layout, allocation, game loop, coaster physics and saves

Scope note: the target changed mid-research from a sandboxed web page to a native 64-bit Windows program in C. The file name is historical. State as of December 2026.

**How to read the labels**
- **[search summary only]**: taken from a search tool's summary of the page. The page itself was not opened. Direct page fetches failed on every site tried (v8.dev, gafferongames.com, web.dev, developer.chrome.com, developer.mozilla.org, surma.dev), so **no source in this file was read in full**. Exact wording and numbers should be checked before being quoted.
- **[measured here]**: C benchmark run for this file. gcc 13.3 `-O2` (baseline x86-64, SSE2) unless stated, Linux, virtual Intel Xeon 2.1 GHz with 4 cores, 48 KB L1d and 2 MB L2 per core. Other jobs shared the machine (load 2 to 3.5), so ranges are wide. Values are the median of 9 process runs, with [min..max]. This is not the player's PC and not Windows, so trust ratios more than absolute times.
- Scripts: `bench-js/c/` (`agents.c`, `alloc.c`, `track.c`, `energy.c`, `gforce.c`, `snap.c`, `save_win.c`).

## Data layout: struct-of-arrays, array-of-structs and cache behaviour

### Takeaway
The big win is keeping rarely used guest data out of the hot loop, not struct-of-arrays as such. A compact 48-byte hot struct matched full struct-of-arrays for the main guest update, and both were 3 to 4 times faster than a 256-byte guest at 20,000 guests. At 5,000 guests or fewer, layout made little difference.

### Cited Findings
Guest update (walk to target, six needs, timer; 48 bytes of hot fields). Microseconds per tick **[measured here]** — [agents.c](bench-js/c/agents.c):

| Guests | 256-byte struct array | 256-byte structs, separate mallocs, shuffled | 48-byte hot struct array | Struct-of-arrays |
|---|---|---|---|---|
| 1,000 | 5.6 [3.9..6.4] | 6.5 [4.3..6.9] | 3.7 [3.6..5.9] | 6.9 [4.5..8.2] |
| 5,000 | 24.5 [23.6..37.4] | 28.3 [27.6..42.7] | 29.4 [21.3..37.3] | 27.8 [20.9..37.1] |
| 20,000 | 409 [314..454] | 286 [278..338] | 101 [98..103] | 102 [101..159] |
| 100,000 | 1644 [1604..2186] | 1827 [1764..2477] | 574 [566..614] | 673 [625..1044] |

- All four layouts gave identical checksums at each size. Differences at 1,000 and 5,000 are within noise. **[measured here]** — [agents.c](bench-js/c/agents.c)
- The jump between 5,000 and 20,000 fits the cache: 5,000 x 256 bytes is 1.3 MB (inside the 2 MB L2), 20,000 x 256 bytes is 5.1 MB (outside it), while 20,000 x 48 bytes is 0.96 MB (inside). Arithmetic from the benchmark's struct sizes and `lscpu`. **[measured here]** — [agents.c](bench-js/c/agents.c)
- For a scan that reads only x and y (such as visibility culling), struct-of-arrays wins hugely once the compiler vectorises. At `-O3 -march=x86-64-v3` (needs AVX2): 5,000 guests took 0.68 us against 11.0 us for the 256-byte struct; 20,000 took 3.2 us against 177 us. At plain `-O2` the gain was small at 5,000 (10.5 against 12.9 us). **[measured here]** — [agents.c](bench-js/c/agents.c)
- The full update did not get that gain from `-O3 -march=x86-64-v3`: struct-of-arrays was 19.8 us at 5,000 and 99 us at 20,000. **[measured here]** — [agents.c](bench-js/c/agents.c)
- Intel's guidance tells developers to prefer structure of arrays for vector processing, because every element in each fetched cache line gets used; array of structures suits encapsulation but vectorises poorly. **[search summary only]** — [Intel vectorization guidelines](https://www.intel.com/content/www/us/en/develop/documentation/cpp-compiler-developer-guide-and-reference/top/optimization-and-programming/vectorization/automatic-vectorization/vectorization-programming-guidelines.html)
- Intel also says array of structures performs better in the few cases where it matches how the data is used. **[search summary only]** — [Intel, Data and layout part 2](https://www.intel.com/content/www/us/en/developer/articles/training/putting-your-data-and-code-in-order-data-and-layout-part-2.html)
- A particle-code study on Haswell found array-of-structs performance falls as the structure gets bigger, because it fills the cache. **[search summary only]** — [SoAx, arXiv 1710.03462](https://arxiv.org/pdf/1710.03462)

### Inferences
- Use split arrays: `GuestHot[]` (position, target, speed, needs, state, timer; 48 bytes or less) and `GuestCold[]` (name, thoughts, inventory, history), joined by index. Keep x and y as their own arrays if the renderer culls or sorts guests every frame.
- Use 32-bit indices instead of pointers. They are smaller, and they save directly to disk.
- Guest movement and needs are not the bottleneck at a few thousand guests. At 8x speed with 40 steps a second (320 steps/s), 5,000 guests at about 28 us is roughly 9 ms of CPU per real second, about 1% of one core on this machine. Path-finding, decisions and drawing will cost more.
- If shipping an AVX2 build, detect it at run time or confirm the target PC supports it. Baseline x86-64 is the safe default.

### Gaps
- No primary source found for hot/cold splitting itself. The evidence here is the benchmark.
- The contiguous 256-byte array was slower than shuffled separate allocations at 20,000 (409 against 286 us). The cause was not investigated; do not read it as "malloc each guest is faster", since it reverses at 100,000.
- Not measured on the user's PC, or on Windows.

## Avoiding per-tick allocation

### Takeaway
Reserve memory once and reuse it. Allocating and freeing one small object per guest per tick cost about 7 times more than a reset-per-tick arena at 5,000 guests, and about 12 times more at 20,000.

### Cited Findings
Create one 48-byte event per guest, read them all, then discard. Microseconds per tick **[measured here]** — [alloc.c](bench-js/c/alloc.c):

| Events per tick | malloc + free (scattered free order) | Arena, reset each tick | Fixed pool |
|---|---|---|---|
| 5,000, median | 83 [81..120] | 11.8 [11.8..19.1] | 10.8 [10.8..17.4] |
| 5,000, 99th percentile | 136 | 26 | 27 |
| 20,000, median | 909 [471..1292] | 74 [47..92] | 48 [43..75] |
| 20,000, 99th percentile | 1634 | 138 | 84 |

- Worst single ticks were noisy in every mode because of the shared machine (at 20,000: 3.1 ms malloc, 0.33 ms arena, 0.36 ms pool, median of per-run maxima). **[measured here]** — [alloc.c](bench-js/c/alloc.c)

### Inferences
- Use three memory groups: permanent (allocated at start), per-park (sized to the guest cap, freed on load), and a frame arena that resets to zero each tick or frame.
- Use fixed-capacity pools with a free list for guests, litter and particles. A hard cap also bounds save size and worst-case tick time.
- Even the slow case is under 1 ms at 5,000. The bigger benefits are predictable frame times and no leaks.

### Gaps
- This is the Linux C library's allocator. The Windows heap was not measured and may differ either way.

## Fixed-timestep game loop, fast-forward and timing on Windows

### Takeaway
Run the simulation at one fixed step, add real time to an accumulator, cap the catch-up, and interpolate for drawing. Fast-forward should run more steps, never larger ones.

### Cited Findings
- Fiedler's article describes the accumulator loop. The leftover accumulator divided by the step gives an alpha in [0,1] used to blend the previous and current physics states for drawing. **[search summary only]** — [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/)
- "Spiral of death": falling behind makes the update simulate more steps to catch up, which puts it further behind. **[search summary only]** — [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/)
- The usual guard is a clamp on frame time. Fiedler's example uses 0.25 s, which is an example value and not a universal constant. **[search summary only]** — reported in a [secondary write-up](https://github.com/kakesinfo/Better-than-Nothing/issues/42) of [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/)
- Without interpolation the leftover time shows as visible stutter. **[search summary only]** — [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/)
- `QueryPerformanceCounter` and `QueryPerformanceFrequency` give timing finer than the system timer. **[search summary only]** — [Microsoft archive blog](https://learn.microsoft.com/nl-nl/archive/blogs/zhanli/how-to-get-high-resolution-timing-info)
- `CREATE_WAITABLE_TIMER_HIGH_RESOLUTION` (with `CreateWaitableTimerEx`) has been available since Windows 10 version 1803, and gives short sleeps; `timeBeginPeriod` can request 1 ms resolution. **[search summary only]** — [Python issue 45429](https://bugs.python.org/issue45429), [siliceum](https://www.siliceum.com/en/blog/post/windows-high-resolution-timers/)
- Reports conflict on the waitable timer: siliceum says reliable results still depend on `timeBeginPeriod(1)`, and vary with CPU load. **[search summary only]** — [siliceum](https://www.siliceum.com/en/blog/post/windows-high-resolution-timers/)
- Larger steps raise integration error in proportion: semi-implicit Euler's peak energy error was 0.036 m of height at 1/60 s and 0.29 m at one 8/60 s step. **[measured here]** — [energy.c](bench-js/c/energy.c)

### Inferences
Suggested loop (own synthesis, not quoted):

```c
double frame = min(now - last, 0.25);            /* clamp: debugger pause, window drag */
acc += frame * speed;                            /* speed = 0, 1, 2, 4, 8 */
double t0 = now_sec();
while (acc >= DT) {
    save_previous_positions(); sim_step(DT); acc -= DT;
    if (now_sec() - t0 > 0.010) { acc = fmod(acc, DT); break; }  /* CPU budget: slow down, don't spiral */
}
render(acc / DT);                                /* alpha */
```

- The CPU-budget break matters more than the 0.25 s clamp here. At 8x, a 0.25 s frame would ask for 80 steps at 40 Hz. When over budget the game runs slower than 8x; show the achieved speed.
- A step of 1/40 s is ample for coaster energy (0.054 m peak error) and halves guest cost against 1/80 s. At 30 m/s a train moves 0.75 m per step, so interpolate **distance along the track** and look the position up from the table. Interpolating 3D positions would cut corners.
- Guests who teleport (enter a ride, load a save) need their previous position set to the current one, or they streak across the screen.
- For repeatable results, use fixed step, seeded random numbers, integer money and time, and no `-ffast-math`. Two builds with different maths libraries can still differ in `sin` or `cos`.
- Clamp or reset the clock after a window drag or resize, since the main message loop can stall there.

### Gaps
- Microsoft's own pages for `QueryPerformanceCounter`, `timeBeginPeriod` and minimised-window timer behaviour did not appear in search results. Measure pacing on the target PC.

## Coaster physics: motion along arc length, integration and energy drift

### Takeaway
Model each train as one number (distance along the track) plus speed, and read position, slope and curvature from an evenly spaced table. It costs about 1 us per step for 20 six-car trains, cannot derail, and semi-implicit Euler or velocity Verlet keeps energy error to centimetres of height after an hour.

### Cited Findings
**Table lookup cost [measured here]** — [track.c](bench-js/c/track.c)
- Evenly spaced table (0.25 m steps, 8 floats per sample, 732 m circuit, 2,929 samples, about 92 KB): 1.01 us [1.00..1.50] per step for 20 trains x 6 cars, or 8.4 ns per car.
- Binary search over a distance table plus direct spline evaluation: 17.8 us [17.7..17.9], or 148 ns per car, about 18 times slower.
- Building the whole table from 60 spline points: about 0.5 ms, so it can be rebuilt on every edit.

**Energy drift on a frictionless closed 800 m circuit, 30 m height range, one simulated hour (about 64 laps) [measured here]** — [energy.c](bench-js/c/energy.c). Values are peak energy error expressed as metres of height:

| Step | Explicit Euler | Semi-implicit Euler | Velocity Verlet | RK4 |
|---|---|---|---|---|
| 1/240 s | 1.93 | 0.0091 | 0.00001 | 0.00000 |
| 1/120 s | 3.87 | 0.018 | 0.00003 | 0.00000 |
| 1/60 s | 7.76 | 0.036 | 0.00012 | 0.00000 |
| 1/40 s | 11.6 | 0.054 | 0.00028 | 0.00000 |
| 1/30 s | 15.5 | 0.073 | 0.00050 | 0.00000 |
| 1/15 s | 30.9 | 0.145 | 0.0020 | 0.00000 |
| 8/60 s | 61.8 | 0.291 | 0.0079 | 0.00003 |

- Explicit Euler steadily gains energy: +7.3 m of height over the hour at 1/60 s, and 81 laps instead of 64. Semi-implicit Euler's average moved only -0.0002 m, so its error oscillates and does not grow. **[measured here]** — [energy.c](bench-js/c/energy.c)
- Reading acceleration from a 32-bit-float table at 0.5 m spacing with linear blending added almost nothing (0.0365 against 0.0363 m at 1/60 s). **[measured here]** — [energy.c](bench-js/c/energy.c)
- In an earlier Node version of the same test, using a stepwise slope (constant within each 0.5 m cell) instead of a blended one was worse: up to 0.13 to 0.15 m peak error at 1/30 s, with the average shifting by up to 0.11 m in the hour. **[measured here]** — [energy.js](bench-js/energy.js)
- Friction must be clamped at zero speed. Applying `-mu*g*sign(v)` without a clamp flipped the train's direction 592 times in 10 s; clamping gave a clean stop. **[measured here]** — [energy.c](bench-js/c/energy.c)

**Theory**
- Semi-implicit Euler is symplectic and almost conserves energy for time-independent systems, while standard Euler's energy tends to rise steadily. **[search summary only]** — [Wikipedia](https://en.wikipedia.org/wiki/Semi-implicit_Euler_method)
- Hairer, Lubich and Wanner show the energy error of symplectic methods such as Störmer-Verlet stays bounded over very long times. **[search summary only]** — [Acta Numerica 2003](https://www.math.kit.edu/ianm3/lehre/geonumint2009s/media/gni_by_stoermer-verlet.pdf)
- Smooth-track motion under constant gravity is described as a good approximation in amusement parks. **[search summary only]** — [The comfortable roller coaster, arXiv 1007.1394](https://arxiv.org/pdf/1007.1394)

### Inferences
Equation of motion along the track (standard mechanics; own derivation), per unit mass, with `h'(s)` the slope of height against distance:

```
a = -g * mean_over_cars(h'(s_i))  -  sign(v)*( mu*mean(|N_i|/m) )  -  0.5*rho*CdA/M * v*|v|  + drive/brake
v += a*dt;   s += v*dt;                       // semi-implicit Euler
```

- Average the slope over all cars. This makes long trains crest hills smoothly, and gives the front and back seats different forces for free.
- General rigid-body physics is not needed: track, wheels and couplings add stiff constraints, and none changes the outcome of a train that cannot leave its rails.
- Semi-implicit Euler is enough. Real friction removes metres of height per lap, far more than its centimetre error. Verlet costs one extra table lookup if finer results are wanted.
- Store in the table: position, forward, up (after banking), slope, and curvature vector. Interpolate all of them, then renormalise the directions.
- Lift hills, launches and brakes are simplest as speed targets with an acceleration limit. Detect a stalled train by speed near zero outside such a section, and let it roll back.

### Gaps
- The drift test uses one smooth analytic circuit. A player-built track with sharp slope changes will show larger error; smooth the slope at piece joints.

## Rider g-forces

### Takeaway
Felt g is acceleration minus gravity, resolved on the seat's axes and divided by g. For the vertical axis in a loop it reduces to v²/(r g) + cos(theta), which gives the textbook 6 g at the bottom and 0 g at the top of an ideal circular loop.

### Cited Findings
- Accelerometers measure components of the vector (a - g), not acceleration. **[search summary only]** — [Pendrill, Student Investigations of Forces in a Roller Coaster Loop](https://physics.gu.se/LISEBERG/eng/pendrill_loop_2013.pdf)
- For a circular loop just completed, energy conservation gives centripetal accelerations of 3 g at the sides and 5 g at the bottom, so riders feel 3 g and 6 g. **[search summary only]** — [Pendrill, Rollercoaster loop shapes](https://www.researchgate.net/publication/228387253_Rollercoaster_loop_shapes)
- Confirmed numerically: differentiating the simulated 3D motion gave 6.000, 3.000 and 0.000 g at bottom, side and top, matching the formula. **[measured here]** — [gforce.c](bench-js/c/gforce.c)
- Standards allow about 6 g, but most modern coasters stay below 5 g. **[search summary only]** — [Pendrill, Roller coaster loop shapes revisited](https://www.researchgate.net/publication/301481325_Roller_coaster_loop_shapes_revisited)
- Position in the train matters: normal force at the top of a loop differs by about 0.5 g between riders. **[search summary only]** — [Pendrill, Student Investigations](https://tivoli.fysik.org/fileadmin/tivolifysik/Liseberg/pendrill_loop_ejp.pdf)
- Real loops use a clothoid (Euler spiral), whose radius falls from bottom to top. **[search summary only]** — [Roller coaster loop shapes revisited](https://www.researchgate.net/publication/301481325_Roller_coaster_loop_shapes_revisited)
- Level turn at 18 m/s, 25 m radius: unbanked gives 1.32 g sideways and 1 g vertical; at the ideal bank of 52.9 degrees it becomes 0 g sideways and 1.66 g vertical. **[measured here]** — [gforce.c](bench-js/c/gforce.c)

### Inferences
General form for any 3D track (own derivation). `T, U, R` are forward, up and right unit vectors of the car after banking; `K = dT/ds` is the curvature vector from the table; `a` is acceleration along the track; `Y` is world up:

```
felt = v*v*K + a*T + g*Y          // = acceleration - gravity
Gz = dot(felt,U)/g   (vertical)   Gy = dot(felt,R)/g   (lateral)   Gx = dot(felt,T)/g
ideal bank for a level turn:  tan(phi) = v*v/(r*g)
```

- A coasting frictionless train always has Gx = 0. Gx appears only from friction, drag, brakes and launches (and for cars whose slope differs from the train average).
- Finite-differenced curvature is noisy. Smooth each g value over about 0.2 s, which also matches the 200 ms threshold used by the standard below.

### Gaps
- The Pendrill papers could not be opened, so equation numbers and exact wording are unverified.

## Friction, drag and accepted g limits

### Takeaway
Use a rolling coefficient of about 0.010 to 0.017 and a tunable drag term. For g limits, 6 g peak vertical is supported by the sources found; the time-dependent and sideways limits come only from weak secondary pages.

### Cited Findings
- Typical rolling resistance of a coaster wheel is 0.010 to 0.017 of the load, according to an industry patent. **[search summary only]** — [US patent 6598919](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6598919) (the search summary did not say which of two related patents, [6375243](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6375243), holds the text)
- An enthusiast engineering site gives 0.009 to 0.018. **[search summary only]** — [Coaster101](https://www.coaster101.com/2011/10/24/coasters-101-wheel-design/)
- Illustration: a 6,000 kg train entering 800 m of level track at 25 m/s leaves at 14.6 m/s (coefficient 0.010) or 11.5 m/s (0.017), losing 21 or 25 m of height equivalent. Mass and a drag area of 4 m² are **assumed**, not sourced. **[measured here]** — [gforce.c](bench-js/c/gforce.c)
- ASTM F2291 separates sustained acceleration (200 ms or longer) from impact (shorter). Its limits apply to sustained acceleration. **[search summary only]** — [Rohde 2024](https://www.vdv-freizeittechnologie.de/files/bilder-vdv/pdf/Rohde-Accelerationlimits-2nd-edition-2024.pdf)
- The limits are for total acceleration including gravity, and for riders 48 inches and taller. **[search summary only]** — [ASTM F2291-2006 copy](https://ia800607.us.archive.org/34/items/gov.law.astm.f2291.2006/astm.f2291.2006.pdf)
- The maximum positive vertical value is 6 g, permitted only with a headrest. **[search summary only]** — [Rohde 2024](https://www.vdv-freizeittechnologie.de/files/bilder-vdv/pdf/Rohde-Accelerationlimits-2nd-edition-2024.pdf)
- Without a headrest the 2006 edition caps time above 1.5 g at 4 seconds. **[search summary only]** — [ASTM F2291-2006 copy](https://www.scribd.com/document/574868555/ASTM-F2291-2006-Standard-Practice-for-Design-of-Amusement-Rides-and-Devices)
- Sustained lateral acceleration of 0.5 g or more needs special restraint consideration. **[search summary only]** — [ASTM F2291-22 copy](https://www.scribd.com/document/974902548/ASTM-F2291-22)
- The standard also limits combinations of axes, not just each axis alone. **[search summary only]** — [US patent 10086297](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10086297) or its sibling [10493367](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10493367) (the summary did not say which; it cites the 2014 edition)
- EN 13814 (2019) harmonised its acceleration limits with ASTM F2291. **[search summary only]** — [Rohde 2024](https://www.vdv-freizeittechnologie.de/files/bilder-vdv/pdf/Rohde-Accelerationlimits-2nd-edition-2024.pdf), [Rohde 2018](https://onlinelibrary.wiley.com/doi/abs/10.1002/stco.201810026)
- **Weak sources, do not present as the standard:** about -2 g briefest and -1.5 g as a design target for negative vertical; about 3 g sideways for a second, then 2 g. **[search summary only]** — hobby pages, probably [thrillzing.com](https://thrillzing.com/science/roller-coaster-g-forces-explained/), [uscalculators.com](https://uscalculators.com/amusement/roller-coaster-g-force-calculator/) or [sensazioni.org](https://sensazioni.org/roller-coaster-g-force-guide); the search summary did not tie each number to one page

### Inferences
- Suggested game values (design choices, not the standard): friction 0.013 as default, rising with ride age. Warn at +5 g, red at +6 g, below -1.5 g, or above 1.5 g sideways, each held for 0.2 s or more. Label them in-game as game ratings, not safety standards.
- Expose friction and drag as tuning constants. Pick the drag area so a typical train loses a believable height per lap.

### Gaps
- No measured drag coefficient or drag area for a coaster train was found.
- The full F2291 limit curves (g against duration, per axis) were not obtained. The current edition appears to be [F2291-26](https://blog.ansi.org/ansi/astm-f2291-standard-practice-amusement-rides/) and is a paid document; sources above mix the 2006 to 2023 editions.

## Save files: safe replacement and versioning on Windows

### Takeaway
Write to a temporary file in the same folder, flush it, then swap it in with `ReplaceFileW`, keeping the old save as a backup. A whole park is a few megabytes, so copy it in under a millisecond and write it from a background thread.

### Cited Findings
- `ReplaceFile` replaces one file with another and can keep a backup of the original. All files must be on the same volume. **[search summary only]** — [Microsoft: ReplaceFileA](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-replacefilea)
- Microsoft recommends against Transactional NTFS and names `ReplaceFile` as one option for single-file updates. **[search summary only]** — [Microsoft: Alternatives to using Transactional NTFS](https://learn.microsoft.com/en-us/windows/win32/fileio/deprecation-of-txf)
- The `ReplaceFile` reference reportedly does not itself say "atomic", and it lists partial-failure cases, including one where the new data still sits under its temporary name and no backup exists. **[search summary only]** — [Microsoft: ReplaceFileA](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-replacefilea)
- `MoveFileEx` with `MOVEFILE_WRITE_THROUGH` does not return until the file is actually moved on disk. **[search summary only]** — [Microsoft Q&A citing the MoveFileExW page](https://learn.microsoft.com/en-us/answers/questions/6057877/supported-user-mode-ntfs-directory-flush-and-durab). One [GitHub issue](https://github.com/SynoSoftware/TinyTorrent2/issues/39) argues the flag only covers copy-and-delete moves, so a same-folder rename does not flush the file's data. Unresolved: call `FlushFileBuffers` on the temporary file first either way.
- New code should use `SHGetKnownFolderPath`; older folder functions are deprecated. **[search summary only]** — [Microsoft: Known Folders](https://learn.microsoft.com/windows/win32/shell/known-folders)
- `FOLDERID_SavedGames` maps to `%USERPROFILE%\Saved Games`. **[search summary only]** — [Factorio forum](https://forums.factorio.com/viewtopic.php?p=435452) (secondary)
- Copying a snapshot took 0.16 ms for 2 MB, 0.45 ms for 4 MB and 1.2 ms for 8 MB. A simple byte-at-a-time CRC-32 took 5.3, 10.6 and 21 ms. **[measured here]** — [snap.c](bench-js/c/snap.c)
- A working write, flush and replace function compiles cleanly with MinGW-w64. **[measured here]** — [save_win.c](bench-js/c/save_win.c)

### Inferences
Sequence:
1. Copy the state into a buffer between simulation steps. Do the rest on a worker thread.
2. `CreateFileW("park.sav.tmp")` in the **same folder**, `WriteFile`, `FlushFileBuffers`, `CloseHandle`. Check every result.
3. If `park.sav` exists, `ReplaceFileW(park.sav, park.sav.tmp, park.sav.bak, ...)`. Otherwise `MoveFileExW(tmp, park.sav, MOVEFILE_WRITE_THROUGH)`.
4. On load, validate `park.sav`; if it is missing or bad, try `.bak`, then `.tmp`. This covers the partial-failure cases.

Format:
- Header: magic bytes, format version, payload size, checksum. Reject bad size or checksum before parsing.
- Body: tagged chunks (`GSTS`, `TRKS`, `MONY`), each with its own length and version, so old programs skip unknown chunks and new ones fill in defaults.
- Write fields explicitly with fixed-width little-endian types. Never dump raw structs, because padding and layout change between versions. Store indices, not pointers.
- Treat a save as untrusted: check every count, index and floating-point value before use.
- Size estimate: 5,000 guests x 256 bytes is 1.3 MB, plus map and tracks. No compression needed.
- Rebuild track tables and path maps on load instead of saving them.
- Keep two or three rotating autosaves as well as the backup.

### Gaps
- Microsoft's `FlushFileBuffers` text did not appear in results. Power-loss behaviour was not tested.
- `save_win.c` was compiled but **never run**. Wine on the research machine aborts even on a trivial program, so test the save path on real Windows.
- Real disk write times on Windows were not measured.
