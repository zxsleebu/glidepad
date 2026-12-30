let
  project = builtins.getFlake (toString ../.);
  pkgs = project.inputs.nixpkgs.legacyPackages.${builtins.currentSystem};
  input = project.packages.${builtins.currentSystem}.default;
in
pkgs.runCommandCC "glidepad-measure" {
  buildInputs = [ input.dev pkgs.udev ];
} ''
  mkdir -p "$out/bin"
  $CC -std=gnu11 -Wall -Wextra -Werror ${./measure.c} -linput -o "$out/bin/measure"
''
