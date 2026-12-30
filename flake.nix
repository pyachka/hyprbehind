{
  description = "Hide windows behind your wallpaper and slide it apart to show them";

  inputs = {
    hyprland.url = "github:hyprwm/Hyprland/v0.57.2";
    nixpkgs.follows = "hyprland/nixpkgs";
  };

  outputs = { self, nixpkgs, hyprland }:
    let
      eachSystem = nixpkgs.lib.genAttrs [ "x86_64-linux" "aarch64-linux" ];
    in {
      packages = eachSystem (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          compositor = hyprland.packages.${system}.hyprland;
        in {
          default = self.packages.${system}.hyprbehind;
          hyprbehind = compositor.stdenv.mkDerivation {
            pname = "hyprbehind";
            version = "0.1.0";
            src = nixpkgs.lib.fileset.toSource {
              root = ./.;
              fileset = nixpkgs.lib.fileset.unions [
                ./Makefile ./src
              ];
            };

            nativeBuildInputs = [
              pkgs.pkg-config pkgs.lua5_5
            ];
            buildInputs = compositor.buildInputs ++ [
              compositor pkgs.libglvnd pkgs.mpv-unwrapped pkgs.lua5_5
            ];

            enableParallelBuilding = true;
            installFlags = [
              "PREFIX=$(out)"
            ];
          };
        });

      checks = eachSystem (system: {
        inherit (self.packages.${system}) hyprbehind;
      });
    };
}
