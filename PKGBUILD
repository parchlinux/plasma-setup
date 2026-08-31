# Maintainer: Parch Linux Developers <info@parchlinux.com>

pkgname=plasma-setup-git
_pkgname=plasma-setup
pkgver=r310.072a568
pkgrel=1
pkgdesc="Initial setup wizard for Parch Linux (KDE Plasma - Bootc compatible)"
arch=('x86_64')
url="https://github.com/parchlinux/plasma-setup"
license=('GPL-2.0-or-later' 'LGPL-2.1-or-later' 'BSD-2-Clause')

depends=(
  'gcc-libs'
  'glibc'
  'qt6-base'
  'qt6-declarative'
  'qt6-svg'
  'kauth'
  'kcoreaddons'
  'ki18n'
  'kpackage'
  'kconfig'
  'kscreen'             # provides KF6Screen
  'kwindowsystem'       # provides libkworkspace
  'kirigami-addons'
  'flatpak'
  'plasma-workspace'    # provides QML modules
  'plasma-desktop'      # provides QML modules like kcm_keyboard
)

makedepends=(
  'git'
  'cmake'
  'extra-cmake-modules'
  'pkgconf'
  'gettext'
)

optdepends=(
  'parch-wallpaper-damavand: Parch default Damavand wallpaper'
  'parch-artwork: Parch branding icons and artwork'
  'bootc: Transactional system updates for immutable Parch images'
)

conflicts=('plasma-setup')
provides=('plasma-setup')

source=("${_pkgname}::git+https://github.com/parchlinux/plasma-setup.git#branch=parch")
md5sums=('SKIP')

pkgver() {
  local commit_count short_sha
  commit_count=$(git -C "${_pkgname}" rev-list --count HEAD 2>/dev/null || echo "0")
  short_sha=$(git -C "${_pkgname}" rev-parse --short=7 HEAD 2>/dev/null || echo "git")
  echo "r${commit_count}.${short_sha}"
}

build() {
  cmake -B build -S "${_pkgname}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCMAKE_INSTALL_LIBEXECDIR=lib
  cmake --build build
}

package() {
  DESTDIR="${pkgdir}" cmake --install build

  # License
  install -Dm644 "${_pkgname}/LICENSES/BSD-2-Clause.txt" \
    "${pkgdir}/usr/share/licenses/${pkgname}/LICENSE"
}

# vim: ts=2 sw=2 et:
