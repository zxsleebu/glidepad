# Build Glidepad for your touchpad

Glidepad targets libinput 1.31.3. Try the generic build first. Standard evdev multitouch devices can opt in by ID without contributing a device patch. The [profile table](../README.md#try-a-profile) shows how to select only the features you want.

## Meson on Linux

Start with a clean copy of the libinput 1.31.3 source outside the Glidepad checkout. Install your distribution's libinput build dependencies, including a C compiler, pkg-config, Meson, Ninja, Python 3, patch, libudev, libevdev, libwacom, mtdev and Lua development files. From the Glidepad directory, choose one command.

```sh
bash tools/build.sh /path/to/libinput-1.31.3
bash tools/build.sh /path/to/libinput-1.31.3 --elan-309f
bash tools/build.sh /path/to/libinput-1.31.3 --patch /path/to/my-touchpad.patch
```

The script copies the source into a new `result-build-*` directory. It applies the generic patch followed by the requested device patches in order, compiles the synthetic tests, then builds the shared library under `build/`. It leaves the original source and installed system libraries alone.

For installation, add the same patch sequence to your distribution's matching libinput package recipe. Keep its library paths, quirks, helpers and udev rules. Use the package manager to switch back to the original package. The binary release targets NixOS x86-64.

## Custom Nix build

Use the flake's builder in your own package definition. The generic patch is always first.

```nix
inputs.glidepad.lib.mkGlidepad {
  inherit pkgs;
  devicePatches = [ ./my-touchpad.patch ];
}
```

The [ELAN example](../patches/elan-309f.patch) adds support for a single controller. Create a new patch against a tree that already contains `glidepad.patch`. Use paths relative to the libinput checkout with `a/` and `b/` prefixes. Only apply the device behavior when the selected ID, hardware identity and requested feature agree. Keep the ordinary path working when a companion device is absent or unreadable.

## Verify and share a profile

Run `python3 tests/run.py /path/to/patched-libinput` for the synthetic C cases. The harness detects whether the ELAN patch is present. Use `python3 -IBS -m unittest discover -s tests` for the offline tool tests. These commands do not open input devices.

When reporting results, include the laptop model, touchpad vendor/product ID, libinput version, compositor, profile and which gestures you tried. Compare with tuning disabled. Report failed gestures as well as improvements. A reproducible synthetic case is particularly useful. Keep raw input traces and private logs off the issue tracker.
