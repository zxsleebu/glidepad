{
  description = "Glidepad – opt-in touchpad gesture recognition for libinput";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.11";

  outputs =
    { nixpkgs, ... }:
    let
      package = pkgs: pkgs.libinput.overrideAttrs (old: {
        patches = (old.patches or [ ]) ++ [ ./glidepad.patch ];
        postPatch = (old.postPatch or "") + ''
          ${pkgs.python3}/bin/python3 ${./tests}/run.py "$PWD"
        '';
      });
      systems = [ "x86_64-linux" "aarch64-linux" ];
    in
    {
      overlays.default = final: prev: { glidepad = package prev; };
      packages = nixpkgs.lib.genAttrs systems (system:
        let libinput = package nixpkgs.legacyPackages.${system};
        in {
          default = libinput.out;
          tools = libinput.bin;
        });
    };
}
