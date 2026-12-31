#!/bin/sh

# Package the 68k library built with an AmigaOS cross compiler.
set -eu

cd "$(dirname "$0")"

revision=$(cat c.lib_rev.rev)
case $revision in
    ''|*[!0-9]*) printf '%s\n' 'Invalid c.lib_rev.rev' >&2; exit 1 ;;
esac
dir_name=clib2-1.$revision
archive=$dir_name-gcc-68k.lha

# Keep staging private and leave any previous archive intact until LhA succeeds.
staging=$(mktemp -d ./.clib2-release.XXXXXX)
trap 'rm -rf "$staging"' 0
trap 'exit 1' HUP INT TERM

mkdir "$staging/$dir_name"
cp -pR lib include changes "$staging/$dir_name"
rm -rf "$staging/$dir_name/include/CVS" "$staging/$dir_name/include/sys/CVS" \
    "$staging/$dir_name/include/arpa/CVS" "$staging/$dir_name/include/netinet/CVS"

# Use LhA method 5, which the Amiga LhA port can unpack.
(
    cd "$staging"
    lha ao5q "$archive" "$dir_name"
)
mv -f "$staging/$archive" "$archive"
