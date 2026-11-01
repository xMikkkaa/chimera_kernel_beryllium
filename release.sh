#!/usr/bin/env bash
# ============================================================================
#  Chimera Kernel Release Build
#  Thin wrapper around compile.sh: only adds the PGO profile. Every other
#  option and step stays in compile.sh, extra arguments pass through as-is.
# ============================================================================

set -euo pipefail

KERNEL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

export CHIMERA_NAME_SUFFIX="-SE"
export CHIMERA_PROFDATA="${CHIMERA_PROFDATA:-${KERNEL_DIR}/profiles/vmlinux.profdata}"
export CHIMERA_SELF="${KERNEL_DIR}/release.sh"

exec "${KERNEL_DIR}/compile.sh" "$@"
