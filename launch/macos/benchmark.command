#!/bin/sh
# Double-click in Finder: `scfa benchmark`, documented in cmake/launch/commands/benchmark.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" benchmark "$@"
