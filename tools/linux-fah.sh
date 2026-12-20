#!/usr/bin/env bash
# Run an official Folding@home Linux binary; never changes system services.
set -euo pipefail
usage() {
    echo "Usage: $0 preflight|run /path/to/official/fah-client [state-directory]"
    echo "Get the current official x86-64 Linux tarball at https://foldingathome.org/download/"
}
[[ $# -ge 2 && $# -le 3 ]] || { usage; exit 2; }
mode=$1
[[ $mode == preflight || $mode == run ]] || { usage; exit 2; }
[[ $(uname -s) == Linux && $(uname -m) == x86_64 ]] || { echo "Requires x86-64 Linux, not the PS4 native OS."; exit 1; }
[[ $EUID -ne 0 ]] || { echo "Do not run as root."; exit 1; }
binary=$(realpath -- "$2")
[[ -f $binary && -x $binary ]] || { echo "Executable not found: $binary"; exit 1; }
echo "Verifying official binary can start on this Linux installation..."
"$binary" --version
if [[ $mode == preflight ]]; then
    "$binary" --info
    echo "Preflight finished. No work unit requested."
    exit
fi
printf 'Run the official client in a private local state directory? Type YES: '
read -r answer
[[ $answer == YES ]] || { echo "Cancelled."; exit 0; }
umask 077
state=${3:-"$HOME/.local/state/foldps4-linux"}
mkdir -p -- "$state"
state=$(realpath -- "$state")
cd -- "$state"
if [[ -e config.xml ]]; then
    echo "Existing config.xml retained. Saved Web Control settings may override CPU limit on subsequent runs."
else
    printf '<config>\n  <cpus v="2"/>\n  <http-addresses v="127.0.0.1:7396"/>\n</config>\n' > config.xml
fi
echo "Open https://app.foldingathome.org/ on THIS Linux machine."
echo "Before pressing Fold: set CPU resources to 2, disable every GPU, and choose your identity."
echo "Start only while awake and monitoring temperature; pause/finish before exiting."
echo "This is the unmodified official Linux client, not a PS4 native port."
exec "$binary" --config="$state/config.xml" --cpus=2 --http-addresses=127.0.0.1:7396 --allow=127.0.0.1 --deny=0/0
