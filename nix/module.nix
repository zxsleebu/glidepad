variants:
{ config, lib, pkgs, ... }:
let
  cfg = config.services.glidepad;
  builds = variants pkgs;
  elan = cfg.elan309f;
  useNoise = elan.noise != "off";
  useElan = elan.jumpReturn || useNoise;
  bool = value: if value then "1" else "0";
  option = type: default: description: lib.mkOption { inherit type default description; };
in
{
  options.services.glidepad = with lib.types; {
    enable = lib.mkEnableOption "Glidepad for a compositor running as a systemd user service";
    device = lib.mkOption {
      type = strMatching "[0-9a-f]{4}:[0-9a-f]{4}";
      example = "1234:abcd";
      description = "Lowercase vendor and product ID of the selected touchpad.";
    };
    compositor = option (strMatching "[a-zA-Z0-9_@.-]+") "niri"
      "Name of the existing systemd user service, without the .service suffix.";
    pointer = option (enum [ "stock" "early" "glidepad" "mac" "mac-steps" "mac-contact" "mac-fast" ])
      "glidepad" "Pointer profile for adaptive acceleration.";
    gestures = option (enum [ "stock" "glidepad" "mac" ]) "glidepad" "Scroll, pinch and swipe recognition.";
    clickpad = lib.mkEnableOption "clickfinger defaults and relaxed thumb handling";
    shortTapGuard = lib.mkEnableOption "rejection of isolated taps up to 20 ms";
    elan309f = {
      jumpReturn = lib.mkEnableOption "experimental ELAN 309f jump-return suppression";
      noise = option (enum [ "off" "noise" "noise-v2" ]) "off" "Experimental power-noise filter.";
      hidraw = option (nullOr (strMatching "/dev/hidraw[0-9]+")) null
        "Already readable ELAN hidraw node for the noise filter.";
    };
  };

  config = lib.mkIf cfg.enable {
    assertions = [
      {
        assertion = !useElan || cfg.device == "04f3:309f";
        message = "Glidepad ELAN fixes require device 04f3:309f.";
      }
      {
        assertion = !useNoise || (elan.hidraw != null && cfg.pointer == "glidepad");
        message = "Glidepad noise filtering requires elan309f.hidraw and the glidepad pointer.";
      }
    ];
    system.replaceDependencies.replacements = [
      {
        oldDependency = pkgs.libinput.out;
        newDependency = if useElan then builds.glidepad-elan-309f.out else builds.glidepad.out;
      }
    ];
    systemd.user.services.${cfg.compositor}.environment = {
      GLIDEPAD_DEVICE = cfg.device;
      GLIDEPAD_POINTER = { stock = "0"; glidepad = "1"; }.${cfg.pointer} or cfg.pointer;
      GLIDEPAD_GESTURES = { stock = "0"; glidepad = "1"; mac = "mac"; }.${cfg.gestures};
      GLIDEPAD_CLICKPAD = bool cfg.clickpad;
      GLIDEPAD_TAPS = if cfg.shortTapGuard then "mac" else "0";
    } // lib.optionalAttrs elan.jumpReturn {
      GLIDEPAD_JUMP_RETURN = "1";
    } // lib.optionalAttrs (useNoise && elan.hidraw != null) {
      GLIDEPAD_ELAN_FILTER = elan.noise;
      GLIDEPAD_ELAN_HIDRAW = elan.hidraw;
    };
  };
}
