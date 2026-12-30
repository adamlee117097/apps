# Loop & Ledger

An original theme-park builder for Windows. You lay paths, place rides, design roller coasters and keep the books in the black. The world is 3D, seen from a classic high angle, and **everything is drawn by the CPU**. There is no game engine and no graphics card code.

## Play

Run `LoopAndLedger.exe`. There is nothing to install.

- It isn't code-signed, so Windows SmartScreen may warn about an unknown publisher. If you trust the file, choose **More info**, then **Run anyway**.
- It needs 64-bit Windows 10 or 11 and a CPU with AVX2.
- Every scenario has its own autosave, written each month and when you close the game, and its own saved park (Menu, **Save park**). There is one quick save (F5) for all of them.
- Saves go in `%LOCALAPPDATA%\LoopAndLedger`.
- Options: `-window` starts in a window, `-threads 8` sets how many CPU threads draw.

## Controls

| Action | Control |
|---|---|
| Move | WASD, or drag with the right mouse button |
| Zoom | Mouse wheel |
| Turn the view | Q and E, or drag with the middle button |
| Turn a building | R |
| Speed | Space pauses, 1 to 4 set the speed |
| Coaster builder | Arrow keys choose turn and slope, Enter builds, Backspace undoes |
| Quick save, quick load | F5, F9 |
| Full screen | F11 or Alt+Enter |
| Speed readout | F3 |

## A first park

1. Extend the path from the gate.
2. Place a ride. It comes with a blue queue tile at the entrance and a path tile at the exit. Drag a **queue line** from the blue tile until it touches your path, then a normal path from the exit tile to your path.
3. Click the ride and open it.
4. Add food, drink, restrooms, bins and a sweeper as guests arrive. A stall's front has to face a path: press R to turn it before you place it.
5. For a coaster, start with a ready-made layout. Or design your own and use **Finish for me** to close the circuit. The yellow arrow shows which way the train leaves the station.

To win a scenario, meet its guest and reputation goals at three month ends in a row before time runs out.

## Build it yourself

See the top of `build.sh`. The two fonts are open source; their licences are in `licenses/`.
