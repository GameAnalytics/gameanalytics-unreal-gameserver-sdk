#!/bin/sh
# Copies the plugin from the repository root into the sample project's Plugins folder.
# (A symlink does not work: UnrealBuildTool resolves it for compiling but not for linking.)
# Run it again after changing the plugin.
set -e
cd "$(dirname "$0")/GAServerSample"
mkdir -p Plugins
rsync -a --delete --exclude Intermediate --exclude Binaries ../../GameAnalytics/ Plugins/GameAnalytics/
echo "Copied ../../GameAnalytics -> Plugins/GameAnalytics"
