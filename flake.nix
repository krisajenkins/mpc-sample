{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-26.11";
    flake-utils.url = "github:numtide/flake-utils";

    # inMusic's MPC Plugin Builder SDK (MIT). Pinned to the v1.1 release.
    mpc-sdk = {
      url = "github:inmusic-software/mpc-plugin-builder-sdk/c2a720c87dd68cec2d95fe0382099f9b279c3707";
      flake = false;
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
      mpc-sdk,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs {
          inherit system;
          config.allowUnfree = true;
          overlays = [
          ];
        };

      in
      {
        packages = { };

        devShells.default =
          with pkgs;
          mkShell {
            buildInputs = [
              python3 # SDK tools (build.py, validate.py, package.py)
              zig # cross compiler for the arm32/arm64 .so files
            ];

            # scripts/build.sh copies this into a writable .sdk/ folder.
            MPC_SDK = "${mpc-sdk}";
          };
      }
    );
}
