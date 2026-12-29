# Glidepad

Glidepad is an opt-in patch for libinput on Linux. It helps distinguish two-finger scrolling, pinch zoom and three-finger swipes. The repository contains the changes against upstream libinput, synthetic tests and a Nix build.

## Hardware compatibility

Glidepad has been tried on one ELAN multitouch clickpad. The gesture thresholds use millimetres, so their accuracy depends on the resolution reported by the device. Two-finger zoom requires two independently tracked touches. Other models may differ in contact tracking, noise and thumb rejection. Test scrolling, zoom and tapping on your device before keeping the settings. Only devices matching `GLIDEPAD_DEVICE` opt in.

## Gestures

- Slide two fingers together to scroll. Once scrolling starts, changing the distance between your fingers will not turn it into zoom. Lift and start a new gesture to zoom. Resting two fingers sends a hold after 20 ms so supporting apps can stop momentum.
- Move two fingers apart or together to zoom. If one finger moves first, Glidepad gives the other finger time to join when the distance between them changes rapidly. A pinch can also move the page in apps that use the gesture's center motion.
- With tap-to-click enabled, steady one-finger motion can start moving the pointer at 0.7 mm instead of waiting for more than 1.3 mm. This can cancel a tap if your finger slides while tapping. A single jump or a reversal does not trigger the lower threshold. Double-tap detection and multi-finger taps keep the original threshold.
- Swipe with three fingers to navigate. A third or fourth finger joining a hold is counted immediately on pads with enough touch slots. If a scroll or pinch is already in progress, a new third contact must last 40 ms. A brief loss of one contact during a swipe is tolerated for 100 ms. The compositor decides what the swipe does.
- On multitouch clickpads, a physical click defaults to secondary click with two fingers. This frees the bottom button area for gestures. The compositor can override the click method.

The selected pad skips thumb detection to avoid accidentally discarding a late finger. A resting thumb can therefore count as an extra contact. Palm detection stays enabled.

## Pointer feel

With adaptive acceleration, one-finger pointer gain increases smoothly up to 900 mm/s. The curve approximates the shape measured on a MacBook Pro in [LibPad, Figure 1a](https://ixlab.cau.ac.kr/papers/libpad-uist25poster.pdf). It keeps libinput's minimum gain and honors the compositor's speed setting. Small movements cover less distance than with stock libinput. Display scale and touchpad hardware also affect the result.

Set `GLIDEPAD_POINTER=early` in the compositor environment to keep the early start with stock acceleration. This can help if another tool slows the pointer over buttons. Use `GLIDEPAD_POINTER=0` to restore both the stock pointer curve and tap movement threshold while keeping Glidepad gestures. The curve does not affect flat acceleration, two-finger scrolling, pinch motion or swipes.

## Build and test

The flake pins nixpkgs and targets libinput 1.31.3. Run `nix build -L` for the library or `nix build -L .#tools` for its command-line tools. The build runs gesture tests on the patched C functions using synthetic touch data. No physical device or elevated permissions are needed for the tests.

Each successful push to main publishes an x86-64 Linux shared library and SHA256SUMS on [GitHub Releases](https://github.com/zxsleebu/glidepad/releases). Pull requests run the build and tests without publishing.

## Prebuilt NixOS package

Use `pkgs.callPackage ./release.nix {}` from this checkout with a pinned release tag, libinput version and SHA-256 from SHA256SUMS. For example, with those fields stored in a JSON file:

```nix
let
  glidepad = (pkgs.callPackage ./release.nix {}) (builtins.fromJSON (builtins.readFile ./glidepad.json));
in {
  system.replaceDependencies.replacements = [
    { oldDependency = pkgs.libinput.out; newDependency = glidepad; }
  ];
  systemd.user.services.niri.environment.GLIDEPAD_DEVICE = "1234:abcd";
}
```

The JSON fields are `tag` (including v), `version` (the libinput version in the asset name) and `sha256` (64 hexadecimal digits). The package verifies the download, restores the Nix prefix and uses the matching system library paths and device data. The raw asset requires this installation step.

## Build from source on NixOS

Add Glidepad to your flake inputs and pass `inputs` to your NixOS module.

```nix
inputs.glidepad.url = "github:zxsleebu/glidepad";
inputs.glidepad.inputs.nixpkgs.follows = "nixpkgs";
```

Use the overlay to build against the same nixpkgs revision as the system. Check patch compatibility before updating libinput. The following example uses niri as a systemd user service.

```nix
{ inputs, pkgs, ... }:
{
  nixpkgs.overlays = [ inputs.glidepad.overlays.default ];
  system.replaceDependencies.replacements = [
    { oldDependency = pkgs.libinput.out; newDependency = pkgs.glidepad.out; }
  ];
  systemd.user.services.niri.environment.GLIDEPAD_DEVICE = "1234:abcd";
}
```

Replace the example with the lowercase, four-digit vendor and product IDs of the touchpad. Find the touchpad in `/proc/bus/input/devices`. The IDs appear on the line above its name. Devices of the same model share this identifier. Switch configurations and log out and back in when convenient.

Without a matching `GLIDEPAD_DEVICE`, the patch leaves standard behavior in place. Set `GLIDEPAD_TUNING=0` to compare against upstream with tracing still available.

## Optional diagnostics

Set `GLIDEPAD_TRACE=1` in the compositor service environment to log gesture summaries to stderr. Tracing is off by default. To inspect niri's current boot, run `journalctl --user -b -u niri.service -g pad-trace`.

Each step shows elapsed milliseconds, counts for hardware contacts, eligible fingers and gesture fingers, then the recognition state. The summary includes timing, relative motion and contact anomalies. No absolute coordinates, key codes or window information are recorded. Treat diagnostic logs as personal data. Nothing is uploaded by the library.

## License

MIT. See [LICENSE](LICENSE) for the upstream notices.
