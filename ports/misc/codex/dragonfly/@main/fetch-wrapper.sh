#!/bin/sh
# Normalize archive metadata as in the FreeBSD port, using ports bsdtar.
set -eu
set -o pipefail
PATH=/bin:/usr/bin:${LOCALBASE:=/usr/local}/bin
out=
url=
args=
while [ "$#" -gt 0 ]; do
    case "$1" in
        -S) shift 2; continue ;;
        -o) out=$2; shift 2; continue ;;
        https://*) url=$1 ;;
    esac
    args="$args $1"
    shift
done
case "$url" in
    https://github.com/*/archive/*) substitution='|^[^/]*/||' ;;
    https://*.googlesource.com/*/+archive/*) substitution='|^||' ;;
    *) exec fetch $args -o "$out" ;;
esac
fetch $args -o - |
    "$LOCALBASE/bin/bsdtar" -cf - --mtime '@0' --numeric-owner \
        --uid 0 --gid 0 -s "$substitution" @- |
    gzip -n > "$out"
