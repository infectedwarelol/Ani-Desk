#!/usr/bin/env bash
set -euo pipefail

readonly package_name="ani-desk"
readonly version="0.2.0"

script_directory="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repository_root="$(cd "${script_directory}/../.." && pwd)"
build_directory="${repository_root}/build-deb"
staging_directory="${build_directory}/staging"
output_directory="${repository_root}/dist"
architecture="$(dpkg --print-architecture)"
maintainer="${DEB_MAINTAINER:-Ani-Desk Maintainer <ani-desk@localhost>}"
package_file="${output_directory}/${package_name}_${version}_${architecture}.deb"

depends="libqt6core6t64 | libqt6core6, libqt6gui6t64 | libqt6gui6, libqt6network6t64 | libqt6network6, libqt6qml6, libqt6quick6, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-window, qml6-module-qtqml-workerscript, qml6-module-qtquick-templates, mpv, curl"
recommends="ani-cli, yt-dlp, ffmpeg, fzf"

cmake -S "${repository_root}" -B "${build_directory}" -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build "${build_directory}" --parallel

rm -rf "${staging_directory}"
DESTDIR="${staging_directory}" cmake --install "${build_directory}"

mkdir -p "${staging_directory}/DEBIAN"
installed_size="$(du -sk "${staging_directory}/usr" | cut -f1)"

cat > "${staging_directory}/DEBIAN/control" <<EOF
Package: ${package_name}
Version: ${version}
Section: video
Priority: optional
Architecture: ${architecture}
Maintainer: ${maintainer}
Installed-Size: ${installed_size}
Depends: ${depends}
Recommends: ${recommends}
Description: Streaming-style desktop GUI for ani-cli
 Qt 6 front end for ani-cli with library, search, playback and dependency checks.
EOF

chmod 0755 "${staging_directory}/DEBIAN"
mkdir -p "${output_directory}"
dpkg-deb --build --root-owner-group "${staging_directory}" "${package_file}"
echo "${package_file}"
