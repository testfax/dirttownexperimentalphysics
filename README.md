# Dirt Town Experimental Physics

A standalone Windows x64 mod for Dirt Town. It protects ground beneath parked tires and tracks, redirects new soil away from steep edges and isolated peaks, and reduces repeated pushes on sleeping excavators. It runs in single player and on the multiplayer host. Guests leave the simulation to the host.

## Before you install

Use [Dirt Town Mod Loader 4.0.0](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.0.0) with a game build it recognizes. This project uses the loader's native mod API.

If you still use **Dirt Town Gauges 2.2.1**, close the game and set `dirt physics = off` in `mod_configs/BucketAngle.ini` before installing this mod. That version already includes the same physics. A gauges-only build needs no changes. You can also run this mod by itself.

## Build and install

Use Python 3.9 or later, Zig 0.17.1 and the [Mod Loader SDK](https://github.com/veilednet/DirtTownModLoader/tree/v4.0.0/sdk) for API 5. Run this command from the project root with the path to the directory containing `modloader.h`.

```sh
python build.py --sdk path/to/sdk
```

Use `--zig path/to/zig` if Zig is outside your PATH. The script builds the DLL, checks the contents of both archives and prints their SHA-256 hashes. Choose one installation method with Dirt Town closed.

- **Extracted folder** — Extract `build/DirtTownExperimentalPhysics-0.1.0-ExtractToMods.zip` into the game's `mods` folder. Check for `DirtTownExperimentalPhysics.dll` and `mod.toml` together in `mods/DirtTownExperimentalPhysics/`.
- **Loader ZIP** — Put `build/DirtTownExperimentalPhysics.zip` directly into `mods` and leave it zipped. Remove any extracted copy first.

To uninstall, close the game and remove the installed folder or ZIP.

## How soil moves

After 15 stationary ticks, the mod protects the support surface beneath each tread. Both ends, the sides and the gap between tracks remain open to new fill. The vertical allowance is 1 mm. Horizontal precision depends on the terrain grid, which uses 25 cm cells on the tested map.

The mod offers incoming soil to nearby lower cells through the game's settling pass. The game decides which deposits become solid ground. The mod adds no visual filler. Wheel spread can redirect new soil pushed toward an isolated peak even while the vehicle moves. Existing spikes and ledges may need to be cut back with a bucket.

For an unoccupied excavator with a steady light load, the mod can skip repeated bucket pushes once the game has put the linked bodies to sleep. Movement, an awake body, a driver returning or a large load change restores the normal reaction.

## Settings

After the first launch, edit `mod_configs/DirtTownExperimentalPhysics.ini` and restart the game. All seven switches default to `on`. To keep custom settings from a combined install, copy the relevant values into this file.

| Setting | Effect of switching it off |
| --- | --- |
| `dirt physics` | Disables the entire mod, including excavator rest. |
| `pile blend` | Keeps support beneath tracks and leaves nearby placement to the game. |
| `bank settling` | Disables nearby placement and wheel spread. |
| `loose dirt` | Stops spreading overflow from full tread cells. |
| `pile damping` | Raises the target grade from 55% to 70%. |
| `wheel spread` | Leaves wheel transfers to the game. This feature needs pile blend and bank settling. |
| `excavator rest` | Restores standard bucket reactions. |

## Verification

Check `mods/modloader.log` for `DirtTownExperimentalPhysics` and `Dirt Physics ready`. Optional features report their status separately. If the required routines cannot be verified, the mod leaves terrain processing to the game.

On the host, park on flat ground for a second. Dump fresh soil on all four sides, let it settle, then drive onto it. Check for `Dirt Physics tread-only protection ready` and `Dirt Physics wheel spread ready`. To test excavator rest, leave a little dirt in the bucket, exit for 20 seconds and check that normal digging resumes when you return.

Run offline tests with a C++17 compiler such as GCC or Clang. The second command also checks a temporary mapped copy of your game executable. It never launches or modifies the game.

```sh
python build.py --test
python build.py --game path/to/dirttown.exe
```

The initial standalone build passed offline checks against Dirt Town 0.2.0 (`25c710534b58`). Live driving, terrain changes and multiplayer still need in-game verification.
