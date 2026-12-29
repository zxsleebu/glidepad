# Install the prebuilt shared object next to the distribution's matching
# quirks, udev rules and helpers. Keep the output name for replaceDependencies.
{ lib, fetchurl, glibc, libinput, patchelf, runCommandLocal, stdenv }:
{ tag, version, sha256 }:
assert stdenv.hostPlatform.system == "x86_64-linux";
assert lib.assertMsg (libinput.version == version)
  "Glidepad targets libinput ${version}, but nixpkgs provides ${libinput.version}. Select a matching release.";
let
  asset = "glidepad-libinput-${version}-x86_64-linux.so";
  binary = fetchurl {
    url = "https://github.com/zxsleebu/glidepad/releases/download/${tag}/${asset}";
    inherit sha256;
  };
in
runCommandLocal "libinput-${version}" {
  nativeBuildInputs = [ patchelf glibc.bin ];
  passthru = { inherit binary tag version; };
} ''
  set -eu
  export LC_ALL=C
  stock=${libinput.out}
  prefix="/nix/store/00000000000000000000000000000000-libinput-${version}"
  test "''${#prefix}" -eq "''${#out}"
  test "$(patchelf --print-soname ${binary})" = libinput.so.10
  grep -aFq "$prefix/share/libinput" ${binary}
  cp -a "$stock" "$out"
  chmod -R u+w "$out"
  so=$(readlink -f "$out/lib/libinput.so.10")
  [[ "$so" == "$out"/lib/* ]]
  sed "s|$prefix|$out|g" ${binary} > "$so"
  patchelf --set-rpath "$(patchelf --print-rpath "$stock/lib/libinput.so.10")" "$so"
  sed -i "s|$stock|$out|g" "$out"/lib/udev/rules.d/*.rules
  grep -aFq "$out/share/libinput" "$so"
  ldd -r "$so" > deps.txt 2>&1
  if grep -E 'not found|undefined symbol' deps.txt; then exit 1; fi
''
