# PROLEAD - A Probing-Based Leakage Detection Tool for Hardware and Software

This repository contains the source code for the hw_sw_co_design-branch of PROLEAD, a probing-based leakage detection framework designed to evaluate the security of hardware designs (provided as Verilog netlists) and software (provided as ARM binaries) against side-channel analysis and fault-injection attacks. To learn more about PROLEAD's capabilities and features, we recommend visiting the <a href="https://github.com/ChairImpSec/PROLEAD/wiki">Wiki</a> to see the list of implemented features.

## Quick Start
To get started quickly, we recommend watching our quick start guide video or reading our quick start guide. Both will explain how to install PROLEAD and provide an example implementation for evaluation.

## Information
For additional information about the features and usage of PROLEAD, refer to the source documentation and the examples in this repository.

## Contact and Support
Please contact <a href="https://github.com/nicolaimueller">Nicolai Müller</a> (nicolai.mueller1@tu-darmstadt.de) or <a href="https://github.com/Niels-ImpSec">Niels Wieser</a> (niels.wieser@tu-darmstadt.de) if you have any questions, comments, if you found a bug that should be corrected, or if you want to reuse PROLEAD or parts of it for your own research projects.

## Nix Build System

The repository ships a [Nix flake](flake.nix) for fully reproducible builds and development shells.

### Prerequisites

- [Nix](https://nixos.org/download/) with flakes enabled
- [devenv](https://devenv.sh/getting-started/) for the development shell
- [nix-direnv](https://github.com/nix-community/nix-direnv) for automatic shell activation

### Development shell

```bash
direnv allow                              # automatic via nix-direnv (first time only)
devenv shell                              # manual alternative I
nix develop --no-pure-eval                # manual alternative II
```

All drop you into a shell with all build tools (meson, ninja, gcc, boost, flint, gcc-arm-embedded, …) and set `PROLEAD`, `PROLEAD_LIB`, `PROLEAD_RELEASE`, and `MIMALLOC_LIB`. The gdstk submodule is not required — the flake pins it independently.

### Building the binary with Nix

```bash
nix build   # produces result/bin/prolead
```
