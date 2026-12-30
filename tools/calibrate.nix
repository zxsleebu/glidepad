let
  project = builtins.getFlake (toString ../.);
  pkgs = project.inputs.nixpkgs.legacyPackages.${builtins.currentSystem};
  inherit (pkgs) lib python3;
  pythonPath = lib.makeSearchPath python3.sitePackages (with python3.pkgs; [ pygobject3 pycairo ]);
  typelibPath = lib.makeSearchPath "lib/girepository-1.0" (with pkgs; [
    gtk4 glib.out gobject-introspection graphene gdk-pixbuf pango.out harfbuzz
  ]);
in
pkgs.writeShellScriptBin "glidepad-python" ''
  # GtkFileChooser uses GSettings even when no desktop settings daemon runs.
  export XDG_DATA_DIRS="${pkgs.gtk4}/share/gsettings-schemas/${pkgs.gtk4.name}:${pkgs.gtk4}/share:''${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
  export GI_TYPELIB_PATH="${typelibPath}"
  export PYTHONPATH="${pythonPath}"
  exec ${python3}/bin/python3 -sSB "$@"
''
