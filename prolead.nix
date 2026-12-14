{
  stdenv,
  pkg-config,
  gnumake,
  boost186,
  flint,
  python312,
  gcc-arm-embedded,
  src,
}:

stdenv.mkDerivation {
  pname = "prolead";
  version = "dev";

  inherit src;

  nativeBuildInputs = [
    pkg-config
    gnumake
  ];

  buildInputs = [
    (boost186.override {
      enablePython = true;
      python = python312;
    })
    flint
    python312
    gcc-arm-embedded
  ];

  buildPhase = ''
    runHook preBuild
    make release -j$NIX_BUILD_CORES
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    mkdir -p $out/bin
    install -m755 release/PROLEAD $out/bin/prolead
    runHook postInstall
  '';
}
