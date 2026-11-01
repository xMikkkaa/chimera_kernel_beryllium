#!/usr/bin/env bash
# ============================================================================
#  Chimera Kernel Build - ARM GNU GCC variant
#  Thin wrapper around compile.sh: only picks the GCC toolchain. Every other
#  option and step stays in compile.sh, extra arguments pass through as-is.
# ============================================================================

set -euo pipefail

KERNEL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

export CHIMERA_TOOLCHAIN="gcc"
export CHIMERA_SELF="${KERNEL_DIR}/gcompile.sh"

exec "${KERNEL_DIR}/compile.sh" "$@"
