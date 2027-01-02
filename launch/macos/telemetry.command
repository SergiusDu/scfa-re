#!/bin/sh
# Double-click in Finder: `scfa telemetry`, documented in cmake/launch/commands/telemetry.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" telemetry "$@"
