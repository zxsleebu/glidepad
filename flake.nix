{
  description = "Glidepad – opt-in touchpad gesture recognition for libinput";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.11";

  outputs =
    { nixpkgs, ... }:
    let
      mkGlidepad = { pkgs, devicePatches ? [ ] }:
        pkgs.libinput.overrideAttrs (old: {
          patches = (old.patches or [ ]) ++ [ ./glidepad.patch ] ++ devicePatches;
          postPatch = (old.postPatch or "") + ''
            ${pkgs.python3}/bin/python3 ${./tests}/run.py "$PWD"
          '';
        });
      variants = pkgs: {
        glidepad = mkGlidepad { inherit pkgs; };
        glidepad-elan-309f = mkGlidepad {
          inherit pkgs;
          devicePatches = [ ./patches/elan-309f.patch ];
        };
      };
      systems = [ "x86_64-linux" "aarch64-linux" ];
    in
    {
      lib = { inherit mkGlidepad; };
      overlays.default = final: prev: variants prev;
      nixosModules.default = import ./nix/module.nix variants;
      packages = nixpkgs.lib.genAttrs systems (system:
        let builds = variants nixpkgs.legacyPackages.${system};
        in {
          default = builds.glidepad.out;
          tools = builds.glidepad.bin;
          elan-309f = builds.glidepad-elan-309f.out;
        });
    };
}
