#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
base="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$HOME/Library/Logs"
exec > >(tee -a "$HOME/Library/Logs/VOXPAINT-install.log") 2>&1
printf '\033[35mDISSONANCE\nVOXPAINT — SPIZDIL EDITION\033[0m\n'
echo "Architecture: $(uname -m)"
echo "Close FL Studio and Logic Pro before continuing."
echo "1) VST3  2) AU  3) Both  4) Uninstall  0) Cancel"
read -r choice
case "$choice" in
  0) exit 0;;
  1) formats="VST3";;
  2) formats="AU";;
  3|4) formats="VST3 AU";;
  *) exit 1;;
esac
echo "Confirm action? [y/N]"
read -r confirm
[[ "$confirm" == y ]] || exit 0
for format in $formats; do
  if [[ "$format" == AU ]]; then folder=Components; ext=component; else folder=VST3; ext=vst3; fi
  name="DISSONANCE VOXPAINT.$ext"
  src="$PWD/$format/$name"
  dest="$base/$folder/$name"
  if [[ "$choice" == 4 ]]; then
    rm -rf -- "$dest"
    continue
  fi
  [[ -d "$src" ]] || { echo "Missing $src"; exit 1; }
  /usr/bin/shasum -a 256 -c SHA256SUMS
  exe=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$src/Contents/Info.plist")
  /usr/bin/lipo "$src/Contents/MacOS/$exe" -verify_arch "$(uname -m)"
  mkdir -p "$base/$folder"
  stage=$(mktemp -d "$base/$folder/.voxpaint.XXXXXX")
  if ! ditto "$src" "$stage/$name"; then rm -rf "$stage"; exit 1; fi
  if [[ -e "$dest" ]]; then mv "$dest" "$stage/previous"; fi
  if ! mv "$stage/$name" "$dest"; then
    if [[ -e "$stage/previous" ]]; then mv "$stage/previous" "$dest"; fi
    exit 1
  fi
  rm -rf "$stage"
  echo "Installed $dest"
  if [[ "$format" == AU ]]; then
    field() { /usr/libexec/PlistBuddy -c "Print :AudioComponents:0:$1" "$dest/Contents/Info.plist"; }
    /usr/bin/auval -v "$(field type)" "$(field subtype)" "$(field manufacturer)" || echo "WARNING: AU validation failed; check log and Logic Plug-in Manager."
  else
    echo "VST3 architecture verified; run FL Studio Plugin Manager scan for host validation."
  fi
done
echo "Use your existing DISSONANCE licence or activate in the plugin. No licence files changed."
echo "Finished. Log: $HOME/Library/Logs/VOXPAINT-install.log"

