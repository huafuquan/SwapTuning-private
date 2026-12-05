#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/opt/homebrew/opt/make/libexec/gnubin:$PATH" THEOS="${THEOS:-$HOME/theos}" THEOS_PACKAGE_SCHEME=roothide
mkdir -p artifacts
exec > >(tee artifacts/mac-build.log) 2>&1
hostname; date; xcrun clang --version
shasum -a 256 -c SOURCE-SHA256SUMS
python3 verify-nice.py
python3 test-freeze-kernel.py
python3 test-freeze-diagnostic.py
python3 test-frozen-runtime.py
python3 test-init-kernel.py
python3 test-control-runtime.py
python3 test-demand-runtime.py
python3 test-drain-runtime.py
python3 test-service-runtime.py
python3 test-cleanup-runtime.py
for t in freeze migration nice status ui targets drain alignment; do
 xcrun clang -fobjc-arc -fblocks -framework Foundation -framework CoreGraphics "tests-$t.m" -o "artifacts/tests-$t"
 "artifacts/tests-$t" 2>&1 | tee "artifacts/$t-tests.log"
done
# Archive extraction through iOS filesystem may materialize symlink placeholders.
# Repair only these two project-owned links, before staging; never shared toolchain.
for d in layout/usr/libexec/hua layout/Library/PreferenceBundles/HuaPrefs.bundle; do
 mkdir -p "$d"
 chmod 755 "$d"
 rm -f "$d/.jbroot"
 ln -s ../../.. "$d/.jbroot"
done
make clean
make package ARCHS=arm64e FINALPACKAGE=1
python3 normalize-deb.py
cp packages/*.deb artifacts/
ldid -e .theos/_/usr/libexec/hua/huad > artifacts/daemon-entitlements.plist
ldid -e .theos/_/Library/PreferenceBundles/HuaPrefs.bundle/HuaPrefs > artifacts/preferences-entitlements.plist
codesign -dvvv .theos/_/usr/libexec/hua/huad 2> artifacts/daemon-signature.txt
codesign -dvvv .theos/_/Library/PreferenceBundles/HuaPrefs.bundle/HuaPrefs 2> artifacts/preferences-signature.txt
otool -l .theos/_/usr/libexec/hua/huad > artifacts/daemon-loadcommands.txt
otool -l .theos/_/Library/PreferenceBundles/HuaPrefs.bundle/HuaPrefs > artifacts/preferences-loadcommands.txt
shasum -a 256 artifacts/*.deb > artifacts/MAC-SHA256SUMS
printf 'MAC BUILD COMPLETE\n'
