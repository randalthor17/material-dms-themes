#!/usr/bin/env bash
# Build and install the m3e Qt style as a Flatpak extension for one KDE runtime branch (6.10, 6.11, ...).
# usage: flatpak/build.sh BRANCH [--system]   Needs: flatpak, flatpak-builder (nix run nixpkgs#flatpak-builder), the KDE SDK
# for BRANCH (flatpak install flathub org.kde.Sdk//BRANCH). Installs into the user installation unless --system.
set -euo pipefail
branch=${1:?usage: build.sh BRANCH [--system]}; scope=--user; [ "${2:-}" = --system ] && scope=--system
here=$(cd "$(dirname "$0")" && pwd); root=$(dirname "$here"); work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
sed -e "s|@BRANCH@|$branch|" -e "s|path: \.\.|path: $root|" "$here/org.kde.KStyle.M3E.yml" > "$work/manifest.yml"
flatpak-builder $scope --disable-rofiles-fuse --force-clean --default-branch="$branch" --install --state-dir="$work/state" "$work/build" "$work/manifest.yml"
echo "installed org.kde.KStyle.M3E//$branch ($scope); restart Flatpak Qt apps on org.kde.Platform//$branch"
