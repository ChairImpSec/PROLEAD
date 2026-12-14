{
  description = "PROLEAD - probing-based leakage detection for masked cryptographic implementations";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
    flake-parts.url = "github:hercules-ci/flake-parts";
    devenv.url = "github:cachix/devenv";
  };

  outputs =
    inputs@{ flake-parts, ... }:
    flake-parts.lib.mkFlake { inherit inputs; } {
      imports = [ inputs.devenv.flakeModule ];
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];

      perSystem =
        { config, pkgs, ... }:
        {
          packages.prolead = pkgs.callPackage ./prolead.nix {
            src = ./.;
          };
          packages.default = config.packages.prolead;

          devenv.shells.default = {
            imports = [ ./devenv.nix ];
          };

          formatter = pkgs.nixfmt-tree;
        };
    };
}
