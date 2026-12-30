# Glidepad

Glidepad patches libinput on Linux so you can tune touchpad gestures and pointer motion independently. Try it if scrolling turns into zoom, a late third finger breaks a swipe, or the cursor feels slow to start moving.

**Start with the generic build.** It uses the multitouch events libinput already receives and needs no extra device permissions. Select your touchpad by vendor and product ID. Devices with a different ID keep their usual behavior. Two devices sharing an ID receive the same settings.

| What you want | Build | Extra access |
| --- | --- | --- |
| Scroll, pinch, swipe, tap and pointer profiles | `nix build` | None |
| Experimental jump suppression on ELAN `04f3:309f` | `nix build .#elan-309f` | None |
| Experimental power-noise filtering on that ELAN | `nix build .#elan-309f` | Read access to the matching hidraw node |
| A build for your own controller | [Apply a local device patch](docs/build.md) | Depends on your patch |

Physical testing so far covers one ELAN1200 clickpad. Other models are welcome for testing. The gesture thresholds depend on the resolution reported by the pad. Pinch needs independent tracking of two fingers and a swipe needs three.

## Try a profile

1. Find the touchpad in `/proc/bus/input/devices`. Read `Vendor` and `Product` on the line above its name. Write each as four lowercase hex digits, for example `1234:abcd`.
2. Build the [NixOS module](#nixos-module) or follow the [Meson instructions](docs/build.md). Building alone leaves your running desktop unchanged.
3. Set the profile on the compositor or input service that loads libinput. Save your work and start a new session. Check two-finger scrolling, a pinch with one finger joining late, and a three-finger swipe.

These settings apply when the device opens. You can change them without recompiling. For a first test, keep normal thumb detection and choose one change at a time.

| Profile | `GLIDEPAD_POINTER` | `GLIDEPAD_GESTURES` | `GLIDEPAD_CLICKPAD` |
| --- | --- | --- | --- |
| Gestures only | `0` | `1` | `0` |
| Pointer only | `1` | `0` | `0` |
| Both | `1` | `1` | `0` |
| Experimental Mac-style pointer and gestures | `mac-fast` | `mac` | `0` |

Every profile requires `GLIDEPAD_DEVICE`. Leave `GLIDEPAD_TAPS` unset for ordinary taps. Select `mac` to reject isolated first taps of 20 ms or less. Set `GLIDEPAD_TUNING=0` for a stock comparison with optional tracing. Remove the settings and restart the session to opt out.

## NixOS module

Add the following flake inputs and pass `inputs` to your NixOS configuration. Pin a revision containing the module.

```nix
inputs.glidepad.url = "github:zxsleebu/glidepad";
inputs.glidepad.inputs.nixpkgs.follows = "nixpkgs";
```

For a compositor running as an existing systemd user service, import the module and replace the example ID. Start with the stock pointer to isolate the gesture changes.

```nix
{ inputs, ... }:
{
  imports = [ inputs.glidepad.nixosModules.default ];
  services.glidepad = {
    enable = true;
    device = "1234:abcd";
    compositor = "niri";
    gestures = "glidepad";
    pointer = "stock";
  };
}
```

The module replaces the system libinput dependency and sets the environment on the named service. Use one installation method at a time. The module defaults to the Glidepad pointer and gestures with stock thumb and click handling. Set `clickpad = true;` to use the original Glidepad clickpad behavior. See [module options](nix/module.nix) and [ELAN setup](docs/elan1200.md). Set `enable = false;` and rebuild to remove the replacement.

## Gestures

- Slide two fingers together to scroll. Once scrolling starts, changing the distance between your fingers will not turn it into zoom. Lift and start a new gesture to zoom. Resting two fingers sends a hold after 20 ms so supporting apps can stop momentum.
- Move two fingers apart or together to zoom. If one finger moves first, Glidepad gives the other finger time to join when the distance between them changes rapidly. A pinch can also move the page in apps that use the gesture's center motion.
- With tap-to-click enabled, steady one-finger motion can start moving the pointer at 0.7 mm instead of waiting for more than 1.3 mm. This can cancel a tap if your finger slides while tapping. A single jump or a reversal does not trigger the lower threshold. Double-tap detection and multi-finger taps keep the original threshold.
- Swipe with three fingers to navigate. A third or fourth finger joining a hold is counted immediately on pads with enough touch slots. If a scroll or pinch is already in progress, a new third contact must last 40 ms. A brief loss of one contact during a swipe is tolerated for 100 ms. The compositor decides what the swipe does.
- With `GLIDEPAD_CLICKPAD=1` on multitouch clickpads, a physical click defaults to secondary click with two fingers. This frees the bottom button area for gestures. The compositor can override the click method.

The clickpad option also skips thumb detection to avoid accidentally discarding a late finger. A resting thumb can therefore count as an extra contact. Palm detection stays enabled. For compatibility with earlier versions, setting only `GLIDEPAD_DEVICE` enables the pointer, gestures and clickpad option. When `GLIDEPAD_CLICKPAD` is unset, it follows gesture tuning.

## Pointer feel

With adaptive acceleration, one-finger pointer gain increases smoothly up to 900 mm/s. The curve approximates the shape measured on a MacBook Pro in [LibPad, Figure 1a](https://ixlab.cau.ac.kr/papers/libpad-uist25poster.pdf). It keeps libinput's minimum gain and honors the compositor's speed setting. Small movements cover less distance than with stock libinput. Display scale and touchpad hardware also affect the result.

Set `GLIDEPAD_POINTER=early` in the compositor environment to keep the early start with stock acceleration. This can help if another tool slows the pointer over buttons. Use `GLIDEPAD_POINTER=0` to restore both the stock pointer curve and tap movement threshold while keeping Glidepad gestures. The curve does not affect flat acceleration, two-finger scrolling, pinch motion or swipes.

### Experimental ELAN noise filter

In the optional `elan-309f` build for ELAN `04f3:309f`, the Glidepad pointer profile can use a matching HID report to damp jitter during a suspected power-noise condition. This is disabled by default. See [the two-station test and opt-in settings](docs/elan1200.md#optional-noise-response) for the observed signature, access requirements and limits.

### Experimental MacBook Pro profile

Start with `GLIDEPAD_POINTER=mac-fast` for the MacBookPro18,3 acceleration profile, landing filter and Glidepad's early motion release. The exported speed maps to libinput speed 0.15. Two-finger arbitration and three-finger swipe weighting (`GLIDEPAD_GESTURES=mac`) and short tap rejection (`GLIDEPAD_TAPS=mac`) are separate opt-ins. See [profile settings, calibration and verification](docs/mac.md).

## Build and test

The flake pins nixpkgs and targets libinput 1.31.3. Run `nix build -L` for the library or `nix build -L .#tools` for its command-line tools. The build runs gesture tests on the patched C functions using synthetic touch data. No physical device or elevated permissions are needed for the tests.

CI builds both variants. Each successful push to main publishes the generic x86-64 NixOS shared library and SHA256SUMS on [GitHub Releases](https://github.com/zxsleebu/glidepad/releases). Pull requests run the build and tests without publishing.

## Prebuilt NixOS package

Use `pkgs.callPackage ./release.nix {}` from this checkout with a pinned release tag, libinput version and SHA-256 from SHA256SUMS. Use a JSON file for the release metadata.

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

## Custom builds

Use `inputs.glidepad.overlays.default` to get `pkgs.glidepad` and `pkgs.glidepad-elan-309f` for your own packaging. The [build guide](docs/build.md) covers custom patches, Meson, tests and what to include in a compatibility report.

## Optional diagnostics

Set `GLIDEPAD_TRACE=1` in the compositor service environment to log gesture summaries to stderr. Tracing is off by default. To inspect niri's current boot, run `journalctl --user -b -u niri.service -g pad-trace`.

Each step shows elapsed milliseconds, counts for hardware contacts, eligible fingers and gesture fingers, then the recognition state. The summary includes timing, relative motion and contact anomalies. No absolute coordinates, key codes or window information are recorded. Treat diagnostic logs as personal data. Nothing is uploaded by the library.

## License

MIT. See [LICENSE](LICENSE) for the upstream notices.
