#!/usr/bin/env bash
# Run independent experiments, retaining each harness exit code.
set -u
if [[ $# -lt 2 || $# -gt 3 || ! $1 =~ ^[0-9]+$ || ! $2 =~ ^[0-9]+$ ]]; then
    echo "Usage: bash scripts/run_batch.sh METRICS_ONLY_COUNT FULL_COUNT [SETTING]" >&2
    exit 2
fi
metrics=$((10#$1))
full=$((10#$2))
setting=${3:-z7020_int16_n32}
case "$setting" in
    z7020_int16_n32|zcu106_int8_n32|zcu106_int8_n64) ;;
    *) echo "Unknown setting: $setting" >&2; exit 2 ;;
esac
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." || exit 1
case "$OSTYPE" in
    msys*|cygwin*)
        if [[ ${HLS_BATCH_KEEP_AWAKE:-} != 1 ]]; then
            windows_bash=$(cygpath -w "$BASH") || exit 1
            exec py scripts/keep_awake.py "$windows_bash" scripts/run_batch.sh "$@"
        fi
        ;;
esac
export PATH="$PATH:/c/Program Files (x86)/GnuWin32/bin:/c/AMDDesignTools/2025.2/Vitis/bin"
mkdir -p "results/$setting" "logs/batch/$setting" || exit 1
next=metrics_only
metrics_seed=0
full_seed=0
while (( metrics > 0 || full > 0 )); do
    if [[ $next == metrics_only ]] && (( metrics > 0 )) || (( full == 0 )); then
        condition=metrics_only
        metrics_seed=$((metrics_seed + 1))
        seed=$metrics_seed
        metrics=$((metrics - 1))
        next=full
    else
        condition=full
        full_seed=$((full_seed + 1))
        seed=$full_seed
        full=$((full - 1))
        next=metrics_only
    fi
    start=$(date --iso-8601=seconds)
    output=$(mktemp) || exit 1
    seed_args=()
    if [[ $setting == zcu106_int8_n64 ]]; then
        seed_args=(--seed "$seed")
    fi
    py -u scripts/harness.py "$condition" --setting "$setting" "${seed_args[@]}" > "$output" 2>&1
    code=$?
    end=$(date --iso-8601=seconds)
    cat "$output"
    run_id=$(sed -n 's/^Run ID: //p' "$output" | head -n 1 | tr -d '\r')
    if [[ -n $run_id ]]; then
        cp "$output" "logs/batch/$setting/${run_id}.log"
    fi
    printf 'start=%s\tend=%s\tcondition=%s\trun_id=%s\texit_code=%s\n' \
        "$start" "$end" "$condition" "${run_id:-unknown}" "$code" >> "results/$setting/batch_log.txt"
    rm -f -- "$output"
done
