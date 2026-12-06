#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=dkms.conf
set +u
source "${SCRIPT_DIR}/dkms.conf"
set -u

SRC_DIR="/usr/src/${PACKAGE_NAME}-${PACKAGE_VERSION}"
MODULES_LOAD_CONF="/etc/modules-load.d/${PACKAGE_NAME}.conf"
SUDO=()
if [ "${EUID}" -ne 0 ]; then
  SUDO=(sudo)
fi
DKMS_BIN="$(command -v dkms || echo /usr/sbin/dkms)"

if [ -x "$DKMS_BIN" ] || command -v dkms >/dev/null 2>&1; then
  "${SUDO[@]}" "$DKMS_BIN" remove "${PACKAGE_NAME}/${PACKAGE_VERSION}" --all 2>/dev/null || true
fi

"${SUDO[@]}" rm -rf "${SRC_DIR}" "${MODULES_LOAD_CONF}"
