{
  description = "Material 3 Expressive themes for KDE, Qt, GTK3 and GTK4, rendered by matugen";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    # Newest material spec (2026) lives on main only, not in the npm release: pinned through flake.lock.
    mcu = { url = "github:material-foundation/material-color-utilities"; flake = false; };
  };

  outputs = { self, nixpkgs, mcu }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAll = f: nixpkgs.lib.genAttrs systems (s: f nixpkgs.legacyPackages.${s});
    in {
      packages = forAll (pkgs: rec {
        # palette.js: material-color-utilities (spec 2026) bundled with esbuild; prints matugen-json.
        palette = pkgs.runCommand "m3e-palette" { nativeBuildInputs = [ pkgs.esbuild ]; } ''
          mkdir -p work/palette $out/bin $out/lib
          cp -r ${./palette/src} work/palette/src
          ln -s ${mcu}/typescript work/mcu
          esbuild work/palette/src/palette.ts --bundle --platform=node --format=cjs \
            --log-level=warning --outfile=$out/lib/palette.js
          cat > $out/bin/m3e-palette <<SH
          #!${pkgs.runtimeShell}
          exec ${pkgs.nodejs}/bin/node $out/lib/palette.js "\$@"
          SH
          chmod +x $out/bin/m3e-palette
        '';
        # Qt Widgets style plugin (+ gallery): tokens come from tokens/m3e.toml, colors from ~/.config/m3e/colors.conf
        qt-style = pkgs.callPackage ./nix/qt-style.nix { };
        baked = pkgs.callPackage ./nix/baked.nix { };
        # Prebuilt Flatpak extension repo (unsigned; add as a remote with --no-gpg-verify). Rebuild: flatpak/build.sh BRANCH --repo flatpak/repo
        flatpak-repo = pkgs.callPackage ./nix/flatpak-repo.nix { };
        default = palette;
      });

      # `nix run github:.../m3e#flatpak-style -- 6.11`: build+install the Qt style extension for a KDE runtime branch (needs the KDE SDK)
      apps = forAll (pkgs: {
        flatpak-style = {
          type = "app";
          program = nixpkgs.lib.getExe (pkgs.writeShellApplication {
            name = "m3e-flatpak-style";
            runtimeInputs = [ pkgs.flatpak-builder ];
            text = ''exec ${self}/flatpak/build.sh "$@"'';
          });
        };
      });

      nixosModules.default = import ./nix/nixos-module.nix self;
      homeManagerModules = {
        default = import ./nix/hm-module.nix self;
        matugen-templates = ./nix/matugen-templates-module.nix;
      };
      overlays.default = final: _: { m3e-qt-style = final.callPackage ./nix/qt-style.nix { }; };

      devShells = forAll (pkgs: {
        default = pkgs.mkShell {
          packages = [
            pkgs.nodejs pkgs.esbuild pkgs.matugen pkgs.jq self.packages.${pkgs.system}.palette
            (pkgs.python3.withPackages (p: [ p.pygobject3 p.playwright ]))
            pkgs.gtk4 pkgs.gtk3 pkgs.libadwaita pkgs.gobject-introspection pkgs.adwaita-icon-theme
            pkgs.xorg-server pkgs.imagemagick
          ];
          PLAYWRIGHT_BROWSERS_PATH = pkgs.playwright-driver.browsers;
          PLAYWRIGHT_SKIP_VALIDATE_HOST_REQUIREMENTS = "true";
        };
      });
    };
}
