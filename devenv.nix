{ pkgs, ... }:
{
  packages = with pkgs; [
    pkg-config
    gnumake
    gcc
    (boost186.override {
      enablePython = true;
      python = python312;
    })
    flint
    python312
    gcc-arm-embedded
    bear
    gdb
    mimalloc
  ];

  env.MIMALLOC_LIB = "${pkgs.mimalloc}/lib/libmimalloc.so";

  enterShell = ''
    export PROLEAD_RELEASE="$(pwd)/release"
    export PROLEAD_LIB="$(pwd)/libs"
    export PROLEAD="$(pwd)/release/PROLEAD"
  '';
}
