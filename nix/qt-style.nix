# Qt Widgets style plugin (+ gallery). Built against the caller's Qt, so the plugin ABI always matches the system.
{ lib, stdenv, cmake, python3, qt6 }:
stdenv.mkDerivation {
  pname = "m3e-qt-style";
  version = "0.1";
  src = lib.fileset.toSource { root = ../.; fileset = lib.fileset.unions [ ../qt-style ../tokens ]; };
  sourceRoot = "source/qt-style";
  nativeBuildInputs = [ cmake python3 qt6.wrapQtAppsHook ];
  buildInputs = [ qt6.qtbase ];
  meta.description = "Material 3 Expressive style for Qt Widgets";
}
