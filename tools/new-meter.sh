#!/usr/bin/env bash
# Usage: tools/new-meter.sh <id> "<Display Name>" [--no-plugin]
#   Creates meters/<id>.cpp from the template (picked up by the suite automatically)
#   and, unless --no-plugin, appends a standalone plugin line to plugins.cmake.
set -euo pipefail
cd "$(dirname "$0")/.."

id="${1:-}"; name="${2:-}"; flag="${3:-}"
if [[ -z "$id" || -z "$name" ]]; then
  echo "usage: tools/new-meter.sh <id> \"<Display Name>\" [--no-plugin]" >&2; exit 1
fi
if [[ ! "$id" =~ ^[a-z][a-z0-9-]*$ ]]; then
  echo "id must be lowercase letters, digits, dashes (e.g. peak-history)" >&2; exit 1
fi
out="meters/$id.cpp"
[[ -e "$out" ]] && { echo "$out already exists" >&2; exit 1; }

# peak-history -> PeakHistory
class=$(echo "$id" | awk -F- '{ s=""; for (i=1;i<=NF;i++) s = s toupper(substr($i,1,1)) substr($i,2); print s }')

sed -e "s/__CLASS__/$class/g" -e "s/__ID__/$id/g" -e "s/__NAME__/$name/g" templates/meter.cpp.in > "$out"
echo "created $out  (class tera::$class)"

if [[ "$flag" != "--no-plugin" ]]; then
  last=$(grep -oE 'Tm[0-9]{2}' plugins.cmake CMakeLists.txt | grep -oE '[0-9]{2}' | sort -n | tail -1)
  next=$(printf "Tm%02d" $((10#$last + 1)))
  echo "terameters_add_plugin(Tm${class} \"TM ${name}\" ${next} ${id})" >> plugins.cmake
  echo "added standalone plugin Tm${class} (code ${next}) to plugins.cmake"
fi
echo "re-run cmake (or just build — sources are globbed with CONFIGURE_DEPENDS)"
