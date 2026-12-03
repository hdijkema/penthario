#!/usr/bin/env bash
# Select an explicit CI signing mode without contacting Apple or reading keys.
set -euo pipefail
mode=${PENTHARIO_SIGNING_MODE:-ad-hoc}
case "$mode" in
    ad-hoc)
        {
            echo 'PENTHARIO_SIGNING_IDENTITY='
            echo 'PENTHARIO_NOTARY_PROFILE='
            echo 'PENTHARIO_NOTARY_KEYCHAIN='
        } >> "${GITHUB_ENV:?GITHUB_ENV is required}"
        echo '::notice::macOS package uses ad-hoc signing and is not notarized by Apple.'
        echo 'macOS signing: **ad-hoc**, without Apple notarization.' >> "${GITHUB_STEP_SUMMARY:?GITHUB_STEP_SUMMARY is required}"
        ;;
    developer-id)
        echo 'macOS signing: **Developer ID**, with Apple notarization.' >> "${GITHUB_STEP_SUMMARY:?GITHUB_STEP_SUMMARY is required}"
        ;;
    *)
        echo "Unsupported macOS signing mode: $mode" >&2
        exit 1
        ;;
esac
