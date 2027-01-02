#!/bin/sh
# For a file manager that runs scripts: `scfa benchmark`, documented in cmake/launch/commands/benchmark.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" benchmark "$@"
