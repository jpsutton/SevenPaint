{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  packages = with pkgs; [
    cmake ninja pkg-config gcc
    qt6.qtbase qt6.qtimageformats qt6.qtsvg qt6.wrapQtAppsHook
    # optional: regenerate resources/sevenpaint.ico and .icns
    imagemagick python3
  ];
}
