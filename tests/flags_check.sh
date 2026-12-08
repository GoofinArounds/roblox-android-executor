#!/usr/bin/env bash
# Process guard for the "zero warnings" claim (Phase 1.6 Discovery 2).
#
# The warning flags in cmake/StandardSettings.cmake only apply to targets that
# are created AFTER the include(). Adding a target before that include silently
# disables every warning, which is how the project spent several phases claiming
# a warning-free build it had never measured. This test fails if that happens
# again, and pins the one place where a warning is deliberately suppressed.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${ROOT}/build"

if [ ! -d "${BUILD}" ]; then
    echo "error: ${BUILD} does not exist; configure/build first" >&2
    exit 1
fi

# A pass over zero files would be vacuous, so require the files to exist.
mapfile -t FLAG_FILES < <(find "${BUILD}" -name flags.make -type f | sort)
if [ "${#FLAG_FILES[@]}" -eq 0 ]; then
    echo "error: no flags.make files found under ${BUILD}" >&2
    echo "       (nothing was built, or the generator is not Makefiles)" >&2
    exit 1
fi

failures=0
checked=0

for f in "${FLAG_FILES[@]}"; do
    # Vendored third-party code (Luau) is not subject to the project's
    # warning-flag policy; it carries its own compile options.
    case "${f}" in
        */third_party/luau/*|*/phase3/luau/*) continue ;;
    esac

    flags="$(sed -n 's/^CXX_FLAGS = //p' "${f}")"
    for required in -Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch; do
        if ! printf '%s\n' "${flags}" | grep -qw -- "${required}"; then
            echo "FAIL: ${f#"${ROOT}/"} is missing ${required}" >&2
            echo "      CXX_FLAGS = ${flags}" >&2
            failures=$((failures + 1))
        fi
    done

    # -Wno-unused-parameter is only legitimate for the Android ABI shim layer,
    # whose entry points must match prototypes while consuming nothing.
    if printf '%s\n' "${flags}" | grep -qw -- "-Wno-unused-parameter"; then
        case "${f}" in
            */android_stubs/*) : ;;
            *)
                echo "FAIL: ${f#"${ROOT}/"} disables -Wunused-parameter outside android_stubs" >&2
                echo "      CXX_FLAGS = ${flags}" >&2
                failures=$((failures + 1))
                ;;
        esac
    fi

    checked=$((checked + 1))
done

if [ "${failures}" -ne 0 ]; then
    echo "${failures} flag problem(s) across ${checked} target(s)" >&2
    exit 1
fi

echo "flags_check: ${checked} target(s) carry -Wall -Wextra -Wpedantic -Wbuiltin-declaration-mismatch"
echo "flags_check: -Wno-unused-parameter confined to android_stubs targets"
exit 0
