#!/bin/bash
# Install the sandbox and executable with their final ownership in the disposable CI runner.
set -euo pipefail
cd "$(dirname "$0")/.."
npm --prefix Desktop run package -- --skip-smoke
root=Saved/Desktop/debian
mkdir -p "$root/DEBIAN" "$root/opt" "$root/usr/share/applications" "$root/usr/share/icons/hicolor/512x512/apps" Saved/Archives
cp -a 'Saved/Desktop/out/Otter Rush-linux-x64' "$root/opt/otter-rush"
cp Desktop/app.png "$root/usr/share/icons/hicolor/512x512/apps/otter-rush.png"
# Electron's extracted tree can be owner-only. Root owns the installed tree.
chmod -R u+rwX,go+rX,go-w "$root"
chmod 0755 "$root/opt/otter-rush/Otter Rush" "$root/opt/otter-rush/chrome_crashpad_handler"
chmod 4755 "$root/opt/otter-rush/chrome-sandbox"
cat > "$root/DEBIAN/control" <<EOF
Package: otter-rush
Version: $(node -p "require('./Desktop/package.json').version")
Architecture: amd64
Section: games
Priority: optional
Maintainer: nearbycoder <10525357+nearbycoder@users.noreply.github.com>
Depends: libgtk-3-0 | libgtk-3-0t64, libnss3, libasound2 | libasound2t64, libgbm1, libxss1, libxtst6, libatk-bridge2.0-0 | libatk-bridge2.0-0t64, libx11-xcb1, libxcb1, libxkbcommon0, libdrm2, libnotify4, libxrandr2, libxcomposite1, libxdamage1, libxfixes3
Description: Otter Rush offline 2v2 aquatic soccer
EOF
cat > "$root/usr/share/applications/otter-rush.desktop" <<'EOF'
[Desktop Entry]
Version=1.0
Name=Otter Rush
Exec="/opt/otter-rush/Otter Rush"
Icon=otter-rush
Terminal=false
Type=Application
Categories=Game;SportsGame;
EOF
dpkg-deb --root-owner-group -Zgzip -z5 --build "$root" Saved/Archives/Otter-Rush-Linux-x64.deb
