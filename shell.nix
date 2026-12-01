{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  packages = with pkgs; [
    cmake ninja pkg-config gcc
    qt6.qtbase qt6.qtimageformats qt6.qtsvg qt6.wrapQtAppsHook
  ];
}
