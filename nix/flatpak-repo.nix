# OSTree repo holding org.kde.KStyle.M3E for the KDE runtime branches it was built for (see flatpak/build.sh --repo).
# Git does not track the empty directories OSTree needs, so recreate them.
{ runCommand }:
runCommand "m3e-flatpak-repo" { } ''
  cp -r ${../flatpak/repo} $out
  chmod -R u+w $out
  mkdir -p $out/{extensions,state,tmp/cache,refs/remotes,refs/mirrors}
''
