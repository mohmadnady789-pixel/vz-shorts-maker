#!/usr/bin/env bash
set -euo pipefail

# Developer-only model fetcher. Models never enter Git.
# The exact GGUF repository/file must be selected and its license/hash recorded
# before redistribution. This script only downloads to a local ignored folder.
MODEL_URL="${VZ_MODEL_URL:-}"
OUTPUT="${VZ_MODEL_OUTPUT:-assets/models/qwen2.5-instruct.gguf}"
if [[ -z "$MODEL_URL" ]]; then
  echo "Set VZ_MODEL_URL to the approved GGUF download URL." >&2
  exit 2
fi
mkdir -p "$(dirname "$OUTPUT")"
command -v curl >/dev/null || { echo "curl is required" >&2; exit 2; }
curl --fail --location --retry 3 "$MODEL_URL" --output "$OUTPUT"
echo "Downloaded to $OUTPUT. Verify upstream license and SHA-256 before use."
