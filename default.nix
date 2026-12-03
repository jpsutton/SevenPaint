{ pkgs ? import <nixpkgs> {} }:
pkgs.stdenv.mkDerivation {
  pname = "sevenpaint";
  version = "7.0.1";
  # only files tracked by git, so local binaries/build dirs never leak in
  src = pkgs.lib.fileset.toSource {
    root = ./.;
    fileset = pkgs.lib.fileset.gitTracked ./.;
  };
  nativeBuildInputs = with pkgs; [ cmake ninja pkg-config qt6.wrapQtAppsHook ];
  buildInputs = with pkgs; [ qt6.qtbase qt6.qtimageformats qt6.qtsvg ];
  cmakeFlags = [ "-DCMAKE_BUILD_TYPE=Release" "-DBUILD_TESTING=OFF" ];
}
