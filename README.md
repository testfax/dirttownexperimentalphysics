# Dirt Town Experimental Physics 0.2.5

A standalone Windows x64 mod for Dirt Town. It adds experimental bucket compaction, protects ground beneath parked tires and tracks, redirects new soil away from steep edges and isolated peaks, and reduces repeated pushes on sleeping excavators. It runs in single player and on the multiplayer host. Guests leave the simulation to the host.

## Before you install

Use [Dirt Town Mod Loader 4.0.0](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.0.0) with a game build it recognizes. This project uses the loader's native mod API.

If you use an older BucketAngle build with built-in Dirt Physics, close the game and set `dirt physics = off` in `mod_configs/BucketAngle.ini` before installing this mod. A gauges-only build needs no changes. You can also run this mod by itself.

## Build and install

Use Python 3.9 or later, Zig 0.17.1 and the [Mod Loader SDK](https://github.com/veilednet/DirtTownModLoader/tree/v4.0.0/sdk) for API 5. Run this command from the project root with the path to the directory containing `modloader.h`.

```sh
python build.py --sdk path/to/sdk
```

Use `--zig path/to/zig` if Zig is outside your PATH. The script builds the DLL, checks the contents of both archives and prints their SHA-256 hashes. Choose one installation method with Dirt Town closed.

- **Extracted folder** — Extract `build/DirtTownExperimentalPhysics_0.2.5.zip` into the game's `mods` folder. Check for `DirtTownExperimentalPhysics.dll` and `mod.toml` together in `mods/DirtTownExperimentalPhysics/`.
- **Loader ZIP** — Put `build/DirtTownExperimentalPhysics.zip` directly into `mods` and leave it zipped. Remove any extracted copy first.

To uninstall, close the game and remove the installed folder or ZIP.

## Bucket compaction

Version 0.2.5 catches more deliberate downward presses when the machine rocks under load or the boom swings through a steep downward arc. Start with the tracks or wheels stopped, keep the stick still and lower the bucket onto a pile of settled dirt. Reaching, swinging or driving continues to block the extra pressure.

This works with stock excavator digging and planing buckets, standard and large loader buckets, and the loader planing bucket. The checks for factory-fitted buckets from 0.2.3 remain in place. Rock buckets, detached tools and unknown specifications are excluded. Track protection and excavator rest are unchanged.

Try this on a copy of a save. Let the grains settle, stop the machine and lower the flat underside onto the crest. Keep lowering briefly, then release, lift and repeat. On an adjacent patch, try dragging with the stick, backing up with the loader and sliding downhill. Dragging can still move soil through the game's normal digging system.

- Look in `mods/DirtTownExperimentalPhysics/DirtTownExperimentalPhysics.log` for `Dirt Physics bucket compaction ready`. The mod logs the first recognized loader and excavator bucket separately. On a site with one stock excavator and one large loader carrying their original buckets, look for `matched excavator 1, loader 1`. The fitted counts identify the new matching path. A rejected type or specification is reported separately for each machine class.
- `bucket pressed` means a qualifying press reached the game's soil routine. `bucket increased compaction` means the packed density actually increased. The first such events appear once per bucket class per site. Later summaries group contacts and report skip reasons. The summary includes `steep cells pressed` and `increased` for cells with at least one accepted contact on a slope of roughly 35° to 53°. Both counts include repeat applications to the same cell. The estimate for guest poses without solver contacts has no measured normals and is excluded from the steep counts.
- In the host log, `lowering ticks` counts evaluated loaded ticks with a local lower command. `assisted ticks` counts ticks where a qualifying assisted patch reached the pressure pass. The skip counts separate `drag`, `released or lifting` and `motion`. Idle ticks can be skipped before contact evaluation.
- The startup line `Bucket frame motion` reports which frame layouts passed the compatibility check. In each summary, `frame samples` counts successful frame reads. `braced ticks` counts presses rescued by this version's extra check. `braced increases` counts the measured density gains on those ticks. These are already included in the overall counts. A single tick can affect multiple cells.
- To compare with the base game, turn off just `bucket compaction` and restart. This stops new presses. Existing changes to saved soil remain.

The mod uses measured tool contacts. When the normal ground contact bears weight, at least one such contact must reach its yield limit. The game can also record positive impulse entirely on a terrain body labeled `field 0`. The mod recognizes this surface through the game’s body table. A field-only load can qualify without a separate ground impulse. Other fields, vehicle hits and ignored contacts supply no pressure. If the table is unavailable, only ordinary ground contacts can qualify for measured pressure. The host log counts field 0 ticks and ticks where every loaded contact was excluded.

A qualifying press must cover at least three cells with load distributed in two horizontal directions. At least 60% of the measured soil impulse must pass the contact tests. The filter evaluates movement at each loaded point, including rotation. It accepts downward motion or a stroke aimed into a slope up to about 53° from horizontal. A stopped impact can use the previous tick's approach only on first contact with the same command and driver.

- **Lowering** — For the locally seated operator, a lower command over 3.5% enables slow presses. A measured stroke needs more than 1.2 cm/s downward and 0.6 cm/s into the soil, with limited sideways motion. Drive, steering, track, reach or swing commands over 4%, strong bucket curl, raising and neutral input block extra pressure. Small angle corrections are allowed. If the local controls are unavailable, the normal motion check still requires more than 4.5 cm/s both down and into the soil.
- **Under load** — If the face stops or follows a small lowering arc, the bucket needs at least 4 kN of measured upward support across a broad patch. The mod allows up to 24 assisted ticks per continuous lower command, equivalent to 0.4 seconds at 60 Hz. Each uses at most 1.5 mm of equivalent normal travel and measured force. Actual downward strokes can still pack after that limit. Releasing and lowering again starts another press. This does not move the bucket or force a density value.
- **Frame movement** — On the local operator's machine, the mod reads frame velocity and rotation at most once per tick, only if an otherwise eligible descending contact fails the normal motion tests. It checks how the bucket moves relative to the frame at the point of contact. When the frame rises, the bucket can still be pushing downward relative to the boom mount. The bucket must still move down and into the soil in world space. A quick downward arc can also qualify when downward motion dominates the horizontal sweep. Both checks require a verified stock carrier with little or no travel. They share the existing 24-tick allowance, pressure limits and load tests. The mod uses this fallback only if the ordinary press would have failed, so a successful press is never counted twice. If frame data is unavailable, the ordinary filter stays active.
- **Dragging** — The filter checks sideways travel separately from the slope angle. A bucket sliding along a bank or scraping across the top should produce no extra pressure. A narrow cutting edge alone cannot qualify.

If a contact misses the center height of a sloping cell, the mod checks the local surface height using the contact normal and distance from that cell’s center. The adjustment is limited to 18 cm. Only cells with qualifying contact can receive extra pressure. Elevation above the original ground does not enter the test.

For measured contacts the game supplies the impulses. The mod divides their upward force by the cell area. An experimental multiplier starts at 1× through 0.15 m/s of inward speed and rises to 4× at 0.60 m/s. Pressure is capped at 1 MPa and travel at 25 mm per tick. The game applies its own non-vibrating material limits and updates terrain and compaction counters. Already dense soil may show no change. The checks estimate the working face from load distribution and motion, so narrow contacts or angled strikes can be skipped.

Bucket compaction is enabled only on the verified Dirt Town 0.2.0 build 27366926 (`25c710534b58`). If the build or required instructions change, this feature stays off. The other features retain their own compatibility checks.

## Multiplayer and logging

Install the update on the host. The host applies compaction for local drivers and guest drivers. A guest running the mod leaves terrain writes to the host. The game distributes ground changes through its existing cell updates. This feature adds no custom packets, extra polling threads or network dependencies.

- The host uses fresh downward movement for guest presses, including slow strokes. A stationary guest pose cannot establish continued lowering. Only the local operator can use the brief stalled press and frame-motion check. The host never applies its own controls to a guest bucket.
- Local solver impulses take priority. A guest bucket must have a known driver and a fresh pose on the host. When impulses are missing, the host can estimate a press from consecutive poses and the game's current tool coverage. This requires at least a 2 by 2 patch touching the soil. The estimate uses 14 kPa before speed scaling, capped at 55 kPa per cell and 100 kN over the patch. It is an approximation.
- For guest estimates, stationary poses, large jumps, overlapping tools, missing coverage and stale updates are skipped. The first observation after a driver change establishes a new starting position. Terrain already compacted persists. The host processes at most 512 additional cell calls per tick, rotating tool priority during heavy use.
- The DLL appends a timestamped log next to itself. With the extracted install it is `mods/DirtTownExperimentalPhysics/DirtTownExperimentalPhysics.log`. If the folder is read-only, the mod uses the shared loader log as a fallback. Check the host log for the active role, tool matches, applied pressure, skip reasons and measured changes. The guest measured and estimated counts identify how the host handled remote presses.
- To verify across PCs, put a guest in a stock excavator and press level fill, then the crest of a settled pile with the bucket. Confirm the host log reports a density increase and compare the same patch on both machines. Trade seats, let the machine stand still, then repeat after reconnecting. Unchanged poses should add no pressure.

The optional C++17 benchmark includes an angled local press with a rising frame. It uses fitted buckets, synthetic field 0 contacts and simulated 30 Hz machine updates with a three-tick delivery delay. It measures mod logic only. Game physics, file writes, network transfer and rendering are outside the benchmark. Run from the source root with a C++17 compiler.

```sh
c++ -std=c++17 -O2 src/benchmark.cpp -o benchmark
./benchmark
```

## How soil moves

After 15 stationary ticks, the mod records the existing soil height under each tread. Version 0.1.1 protects terrain cells that overlap a tread, including cells with their center just outside the edge. Each tread is handled separately. Cells entirely beyond its ends and sides, including the gap between tracks, remain available. The test map uses 25 cm cells, so a cell partially covered by a track can also limit fill on the exposed part.

The limit for new fill starts 1 mm above the soil. A lifted roller no longer creates extra capacity. When soil compacts or is removed under the tread, the limit follows it down. The mod keeps the same limits as a parked machine rocks, within a quarter cell of horizontal drift, up to 8 cm, and 55 cm of vertical roller movement. Larger motion and tread travel switch back to the moving footprint. The mod never forces the vehicle down, changes its mass or erases existing terrain.

The mod offers incoming soil to nearby lower cells through the game's settling pass. The game decides which deposits become solid ground. The mod adds no visual filler. A deposit targeting the middle of a tread can travel through covered cells to an open edge. Wheel spread also tries to move material displaced by a wheel to nearby level or lower ground outside a parked tread. The search stays within the same terrain block. If it finds no safe destination, the game handles that transfer. The isolated-peak check remains active while driving. Existing spikes and ledges may need to be cut back with a bucket.

For an unoccupied excavator with a steady light load, the mod can skip repeated bucket pushes once the game has put the linked bodies to sleep. Movement, an awake body, a driver returning or a large load change restores the normal reaction.

## Settings

After the first launch, edit `mod_configs/DirtTownExperimentalPhysics.ini` and restart the game. All eight switches default to `on`. To keep custom settings from a combined install, copy the relevant values into this file.

| Setting | Effect of switching it off |
| --- | --- |
| `dirt physics` | Disables the entire mod, including excavator rest. |
| `pile blend` | Keeps support beneath tracks and leaves nearby placement to the game. |
| `bank settling` | Disables nearby placement and wheel spread. |
| `loose dirt` | Stops spreading overflow from full tread cells. |
| `pile damping` | Raises the target grade from 55% to 70%. |
| `wheel spread` | Leaves transfers under parked tracks and onto isolated peaks to the game. This feature needs pile blend and bank settling. |
| `excavator rest` | Restores standard bucket reactions. |
| `bucket compaction` | Leaves bucket pressure entirely to the game. |

## Verification

Check `mods/DirtTownExperimentalPhysics/DirtTownExperimentalPhysics.log` for `v0.2.5` and `Dirt Physics ready`. Optional features report their status separately. If the required routines cannot be verified, the mod leaves terrain processing to the game.

On the host, park on flat ground for a second. Dump fresh soil on all four sides, let it settle, then drive onto it. Check for `Dirt Physics tread-only protection ready` and `Dirt Physics wheel spread ready`. To test excavator rest, leave a little dirt in the bucket, exit for 20 seconds and check that normal digging resumes when you return.

Run offline tests with a C++17 compiler such as GCC or Clang. The second command also checks a temporary mapped copy of your game executable. It never launches or modifies the game.

```sh
python build.py --test
python build.py --game path/to/dirttown.exe
```

One 0.2.5 regression test uses the excavator input, frame position, linear and angular velocity and four rounded load points from F8 tick 153729. The bucket velocity and soil heights are modeled. It checks that a downward press with some horizontal travel can qualify while an active reach command or pure sideways travel blocks it. Separate tests cover loader frame motion, invalid frames, driver changes, an already accepted impact, edge contact, downhill travel and the assistance limit.

Other tests use the lower command and six rounded contact points from F8 tick 138953. They model slow downward motion, a loaded stop, sideways travel and release at those contacts. They also test a 45° crest, the hold limit, weak loads, downhill travel, drag commands during an impact, missing controls, handover and slow guest motion. The offline harness substitutes game calls, velocities and surface heights. Live soil response and multiplayer still need in-game verification.

Other checks cover fitted and standalone buckets, numbered machines, invalid body tables, field 0, other surface IDs, mixed loads, raised fill, a 45° crest, contact height across a sloped cell, motion down and into a slope, downhill sliding, held buckets, edge and side loads, rock bucket exclusions, pressure caps, guest poses and density readback with mocked game calls. A regression test uses four rounded bucket contacts from F8 tick 92478 with a simulated vertical stroke, modeled terrain heights and a simulated field table. The executable check verifies the game build, call targets, machine input reads and layout signatures.

Version 0.1.1 passed the offline checks on Dirt Town 0.2.0 build 27366926 (`25c710534b58`). The regression test uses body position and angle samples from capture 57452 with interpolated movement, modeled track geometry and one hypothetical deposit per tick. At the sampled tread cell, 0.1.0 left 78 of 360 opportunities open during this test. Version 0.1.1 left zero. These counts describe the mod's deposit limit. The recording does not include actual terrain height changes at each roller over time.

To check in game, use fresh ground with the same excavator. Stay seated, stop the tracks for a second and dump close to one end. Leave the bucket clear and watch the frame for ten seconds. Repeat the dump, then drive away and check normal climbing. Look for `v0.2.5` and `Tread edge coverage active` in the mod log. The messages `lowered` and `redirected a parked tread transfer` appear only if those events occur. In-game movement and multiplayer behavior still need verification.
