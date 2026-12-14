# MPC Sample plugins

Third-party plugins for the Akai MPC Sample, built with inMusic's [MPC Plugin Builder SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk).

| Plugin                         | What it is                                                     |
| ------------------------------ | -------------------------------------------------------------- |
| [Ringlet](Ringlet/README.md)   | A port of the Mutable Instruments Rings resonator, as Knob FX. |

Download builds from the [releases page](https://github.com/krisajenkins/mpc-sample/releases). Install instructions are in each plugin's README and in `INSTALL.txt` inside the zip.

Background: [Rings on the MPC Sample: feasibility report](Ringlet/Rings%20on%20the%20MPC%20Sample%20feasibility%20report.md).

## Building

Dependencies (Python 3, Zig, and the pinned SDK) come from `flake.nix`:

```sh
direnv allow     # or: nix develop
make             # build + validate -> Ringlet/build/
make test        # also run the SDK host simulator
make package     # zip it -> dist/ringlet-<version>-mpc.zip
make clean       # remove build output (make distclean also drops .sdk/ and .zig-cache/)
```

Make copies the SDK from the Nix store into a writable `.sdk/` folder (the SDK builds its `host_sim` into its own tree), then runs the SDK's `tools/build.py`, but only when a source file, `plugin.json` or the SDK has changed. Extra flags go to `build.py` via `BUILD_FLAGS`, e.g. `make BUILD_FLAGS="--target arm64 --verbose"`.

## Releasing

CI builds, validates and tests every push to `main` and every pull request.

To release, bump `version` in `Ringlet/plugin.json` (and `info.version` in `Ringlet/src/Ringlet.cpp`), then push a matching tag:

```sh
jj tag set v0.2.0 -r @-
jj git push --tag v0.2.0
```

The release workflow checks that the tag matches `plugin.json`, builds, and attaches the zip to a GitHub release.

## Licence

MIT. See [LICENSE](LICENSE). Rings and stmlib are © Emilie Gillet, MIT.
