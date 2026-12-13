#!/bin/sh
set -eu
tree=${1:?Provide the image root}
apps=$tree/usr/share/applications
# Preserve translations and game-specific actions from the distribution.
sed -i 's|^Exec=kpat -qwindowtitle %c %u$|Exec=kpat --gametype klondike|' "$apps/org.kde.kpat.desktop"
sed -i 's|^Exec=/usr/bin/kclock|Exec=env QT_QUICK_BACKEND=software QT_NO_CPU_FEATURE=avx512f /usr/bin/kclock|' "$apps/org.kde.kclock.desktop"
