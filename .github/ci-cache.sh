#!/bin/sh
# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0
# ci-cache.sh: manages CI build and test-pass caches so the shared toolchain cache stays bounded to the current
# revision and test passes are cached as a single archive instead of hundreds of thousands of loose files.
#   ci-cache.sh restore-passes ARCHIVE CACHE_DIR
#   ci-cache.sh pack-passes BEGAN CACHE_DIR OUT_ARCHIVE
#   ci-cache.sh merge-passes PREV_ARCHIVE PARTS_DIR OUT_ARCHIVE [MAX_AGE_MINUTES] [MAX_FILES]
#   ci-cache.sh prepare-build BEGAN CACHE_DIR
#   ci-cache.sh prune-build BEGAN CACHE_DIR
#   ci-cache.sh prune-units UNITS_DIR [MAX_KB]
#   ci-cache.sh prune-toolchain-units UNITS_DIR [MAX_KB]
#   ci-cache.sh scan-secrets GITLEAKS_BIN STATE_FILE [REPO_DIR]
set -eu

PRUNE_ENTRY_FOLDERS="compilers tools prebuilt libraries bare debug c components scripts doc-libraries rules lsp profile vm-entry profile-bin doc-ref release-python"
PRUNE_FILE_FOLDERS="units functions clang thinlto imports structure notices packed kept costly vhtml fmt eval linux-exports node vscode text"

is_fresh() {
    find "$1" -newer "$2" -print 2>/dev/null | grep -q .
}

tar_zstd_create() {
    if command -v zstd >/dev/null 2>&1 && tar --version 2>/dev/null | grep -q 'GNU tar'; then
        tar -I 'zstd -1 -T0' "$@"
    else
        tar --zstd "$@"
    fi
}

rm_list() {
    dir=$1
    if printf '' | xargs -r true 2>/dev/null; then
        (cd "$dir" && tr '\n' '\0' | xargs -0 -r rm -f --)
    else
        (cd "$dir" && while IFS= read -r rel; do [ -n "$rel" ] && rm -f -- "$rel"; done)
    fi
}

restore_passes() {
    archive=$1 cache=$2
    mkdir -p "$cache/outcomes"
    # Mark cache freshly pruned so ephemeral CI runners do not launch a detached cache-prune mid-test and evict
    # restored passes whose mtimes were backdated past touchStale's 1h debounce.
    touch "$cache/.artifacts-pruned"
    [ -s "$archive" ] || return 0
    if ! tar --zstd -xf "$archive" -C "$cache/outcomes"; then
        echo "ci-cache: ignoring unreadable passes archive $archive" >&2
        rm -rf "$cache/outcomes"
        mkdir -p "$cache/outcomes"
        return 0
    fi
    # Backdate <65m restored passes past touchStale's 1h debounce so cache hits during this run refresh mtimes past
    # BEGAN and stay live under merge-passes LRU eviction, while older cross-run timestamps remain intact.
    pass_stamp=$(date -u -d '65 minutes ago' +%Y%m%d%H%M.%S 2>/dev/null || date -u -v-65M +%Y%m%d%H%M.%S)
    cutoff=$(mktemp)
    env TZ=UTC touch -t "$pass_stamp" "$cutoff"
    find "$cache/outcomes" -type f -newer "$cutoff" -exec env TZ=UTC touch -t "$pass_stamp" {} + 2>/dev/null || true
    rm -f "$cutoff"
    touch "$cache/.artifacts-pruned"
}

pack_passes() {
    began=$1 cache=$2 out=$3
    [ -e "$began" ] || { rm -f "$out"; return 0; }
    mkdir -p "$cache/outcomes"
    list=$(mktemp)
    trap 'rm -f "$list"' EXIT
    # The cache's own clean-up may still remove old files here: a file that goes away is not packed, and is no failure.
    (cd "$cache/outcomes" && find . -ignore_readdir_race -type f ! -name '*.why' ! -name '.*' -newer "$began" -print0 > "$list")
    if [ -s "$list" ]; then
        mkdir -p "$(dirname "$out")"
        (cd "$cache/outcomes" && tar_zstd_create --ignore-failed-read --null -T "$list" -cf "$out.tmp")
        mv "$out.tmp" "$out"
    else
        rm -f "$out"
    fi
    rm -f "$list"
    trap - EXIT
}

merge_passes() {
    prev=$1 parts_dir=$2 out=$3 max_age=${4:-1440} max_files=${5:-200000}
    stage=$(mktemp -d)
    list=$(mktemp)
    if [ "${CI_CACHE_NO_CLEANUP:-0}" = 1 ]; then
        trap 'rm -f "$list" "$out.tmp"' EXIT
    else
        trap 'rm -rf "$stage" "$list" "$out.tmp"' EXIT
    fi
    if [ -s "$prev" ]; then
        if ! tar --zstd -xf "$prev" -C "$stage"; then
            echo "ci-cache: ignoring unreadable previous passes archive $prev" >&2
            rm -rf "$stage"
            stage=$(mktemp -d)
        fi
    fi
    find "$stage" -type f \( -mmin "+$max_age" -o -name '*.why' -o -name '.*' \) -delete
    find "$stage" -mindepth 1 -type d -empty -delete
    if [ -d "$parts_dir" ]; then
        for part in "$parts_dir"/*.tar.zst; do
            [ -s "$part" ] || continue
            tar --zstd -xf "$part" -C "$stage" || echo "ci-cache: skipping unreadable part $part" >&2
        done
    fi
    if [ "$max_files" -gt 0 ]; then
        count=$(find "$stage" -type f | wc -l | tr -d ' ')
        if [ "$count" -gt "$max_files" ]; then
            if find "$stage" -maxdepth 0 -printf '' >/dev/null 2>&1; then
                find "$stage" -type f -printf '%T@\t%P\n' | LC_ALL=C sort -rn | tail -n "+$((max_files + 1))" | cut -f2- |
                    rm_list "$stage"
            else
                (cd "$stage" && ls -1t) | tail -n "+$((max_files + 1))" |
                    rm_list "$stage"
            fi
            find "$stage" -mindepth 1 -type d -empty -delete
        fi
    fi
    (cd "$stage" && find . -type f -print0 > "$list")
    if [ -s "$list" ]; then
        mkdir -p "$(dirname "$out")"
        (cd "$stage" && tar_zstd_create --null -T "$list" -cf "$out.tmp")
        mv "$out.tmp" "$out"
        count=$(tr -dc '\0' < "$list" | wc -c | tr -d ' ')
        size=$(du -sh "$out" | cut -f1)
        echo "passes: $count files, $size"
    else
        rm -f "$out"
        echo "passes: 0 files"
    fi
    if [ "${CI_CACHE_NO_CLEANUP:-0}" = 1 ]; then
        rm -f "$list"
    else
        rm -rf "$stage" "$list"
    fi
    trap - EXIT
}

prune_entry_folder() {
    folder=$1 began=$2
    [ -d "$folder" ] || return 0
    for entry in "$folder"/* "$folder"/.*; do
        base=${entry##*/}
        case "$base" in ('.'|'..'|'*'|'.*') continue ;; esac
        [ -e "$entry" ] || [ -L "$entry" ] || continue
        case "$base" in
            (.*) rm -rf "$entry"; continue ;;
        esac
        if ! is_fresh "$entry" "$began"; then
            rm -rf "$entry"
        fi
    done
}

prepare_build() {
    began=$1 cache=$2
    # Backdate restored build-cache entries past the 1-hour touch_stale/touchStale debounce so cache hits during
    # this CI run refresh mtimes past BEGAN and survive prune_build, while genuinely unused entries stay stale.
    # For units/, backdate only entries newer than 65 minutes so <1h hits refresh their mtime while older
    # cross-run LRU timestamps stay intact. Leave python/, testdata/, and runtime/ untouched so their own
    # retention rules stay accurate.
    if [ -d "$cache" ]; then
        stamp=$(date -u -d '2 hours ago' +%Y%m%d%H%M.%S 2>/dev/null || date -u -v-2H +%Y%m%d%H%M.%S)
        for folder in runs $PRUNE_ENTRY_FOLDERS $PRUNE_FILE_FOLDERS; do
            [ "$folder" = units ] && continue
            [ -d "$cache/$folder" ] || continue
            find "$cache/$folder" \( -type f -o -type d \) -exec env TZ=UTC touch -t "$stamp" {} + 2>/dev/null || true
        done
        if [ -d "$cache/units" ]; then
            unit_stamp=$(date -u -d '65 minutes ago' +%Y%m%d%H%M.%S 2>/dev/null || date -u -v-65M +%Y%m%d%H%M.%S)
            cutoff=$(mktemp)
            env TZ=UTC touch -t "$unit_stamp" "$cutoff"
            find "$cache/units" \( -type f -o -type d \) -newer "$cutoff" -exec env TZ=UTC touch -t "$unit_stamp" {} + 2>/dev/null || true
            rm -f "$cutoff"
        fi
        if [ -d "$cache/runtime" ]; then
            find "$cache/runtime" -maxdepth 1 -type f -name 'libvok_runtime-*.a' -exec env TZ=UTC touch -t "$stamp" {} + 2>/dev/null || true
        fi
    fi
    # Set BEGAN 2 s in the past so immediate cache-hit touches are strictly newer even on 1-second filesystems.
    began_stamp=$(date -u -d '2 seconds ago' +%Y%m%d%H%M.%S 2>/dev/null || date -u -v-2S +%Y%m%d%H%M.%S)
    env TZ=UTC touch -t "$began_stamp" "$began"
}

prune_build() {
    began=$1 cache=$2
    [ -e "$began" ] && [ -d "$cache" ] || return 0
    # Drop pass outcomes (stored in their own passes-v3 archive) and ephemeral/local state.
    for folder in outcomes kv work live locks tests linked durations red sock edit-locks shared; do
        rm -rf "$cache/$folder"
    done
    for stale in "$cache"/sdk-digests-* "$cache"/.artifacts-* "$cache"/.prune*; do
        [ -e "$stale" ] || [ -L "$stale" ] || continue
        rm -rf "$stale"
    done
    # Keep only the current live host binary and programs explicitly warmed in this run (runs/.warmed);
    # drop stale or unrecorded per-test executables.
    if [ -d "$cache/runs" ]; then
        warmed_list=""
        if [ -f "$cache/runs/.warmed" ] && is_fresh "$cache/runs/.warmed" "$began"; then
            warmed_list=$(cat "$cache/runs/.warmed")
        fi
        for entry in "$cache/runs"/* "$cache/runs"/.*; do
            base=${entry##*/}
            case "$base" in ('.'|'..'|'*'|'.*') continue ;; esac
            [ -e "$entry" ] || [ -L "$entry" ] || continue
            case "$base" in
                (host-*)
                    if is_fresh "$entry" "$began"; then continue; fi ;;
                (.warmed)
                    if [ -n "$warmed_list" ]; then continue; fi ;;
            esac
            if [ -n "$warmed_list" ]; then
                stem=${base%%.*}
                if printf '%s\n' "$warmed_list" | grep -Fxq -- "$stem" \
                    && [ -e "$cache/runs/$stem" ] && is_fresh "$cache/runs/$stem" "$began"; then
                    continue
                fi
            fi
            rm -rf "$entry"
        done
    fi
    # Keep only entries created or touched during this build.
    for folder in $PRUNE_ENTRY_FOLDERS; do
        prune_entry_folder "$cache/$folder" "$began"
    done
    if [ -d "$cache/libraries/stamps" ]; then
        find "$cache/libraries/stamps" -type f ! -newer "$began" -delete
        find "$cache/libraries/stamps" -mindepth 1 -type d -empty -delete
    fi
    # Keep only individual compiled units/objects created or touched during this build.
    for folder in $PRUNE_FILE_FOLDERS; do
        [ -d "$cache/$folder" ] || continue
        find "$cache/$folder" -type f ! -newer "$began" -delete
        find "$cache/$folder" -mindepth 1 -type d -empty -delete
    done
    # Keep shared testdata objects (not touched on hit) and drop temporary fetch/check stamps.
    if [ -d "$cache/testdata" ]; then
        for temp in "$cache/testdata"/checked-* "$cache/testdata"/fetch.* "$cache/testdata"/archive.*; do
            [ -e "$temp" ] || [ -L "$temp" ] || continue
            rm -rf "$temp"
        done
    fi
    # Keep libuv source/archive and the current revision's libvok_runtime archive in runtime/, dropping stale/temp files.
    if [ -d "$cache/runtime" ]; then
        for temp in "$cache/runtime"/libuv-build.* "$cache/runtime"/*.a.[0-9]* "$cache/runtime"/*.tar.gz.[0-9]*; do
            [ -e "$temp" ] || [ -L "$temp" ] || continue
            rm -rf "$temp"
        done
        find "$cache/runtime" -maxdepth 1 -type f -name 'libvok_runtime-*.a' ! -newer "$began" -delete
    fi
    # Keep recent CPython builds (small, ~32 MB, not every job touches them) bounded to 7 days.
    if [ -d "$cache/python" ]; then
        for entry in "$cache/python"/* "$cache/python"/.*; do
            base=${entry##*/}
            case "$base" in ('.'|'..'|'*'|'.*') continue ;; esac
            [ -e "$entry" ] || [ -L "$entry" ] || continue
            case "$base" in
                (.*) rm -rf "$entry"; continue ;;
            esac
            if ! find "$entry" -mtime -7 -print 2>/dev/null | grep -q .; then
                rm -rf "$entry"
            fi
        done
    fi
    echo "build cache after prune: $(du -sh "$cache" 2>/dev/null | cut -f1)"
}

prune_units() {
    dir=$1 max_kb=${2:-921600}
    [ -d "$dir" ] || return 0
    max_bytes=$((max_kb * 1024))
    # Drop temporary dot files and huge joined library objects (*-release.o ~678 MiB per generation, already kept
    # in vok-v4 under libraries/<key>/unit.o and re-linkable from *-O1-unit.o in ~1 s) along with their .library
    # records and un-gzipped *-library.ll dumps so incremental per-unit objects stay within the warm LRU budget.
    find "$dir" -type f \( -name '.*' -o -name '*-release.o' -o -name '*-release.o.sha256' -o -name '*-library.ll' -o -name '*.library' \) -delete
    if find "$dir" -maxdepth 0 -printf '' >/dev/null 2>&1; then
        find "$dir" -type f -printf '%T@\t%s\t%P\n' | LC_ALL=C sort -rn | awk -F'\t' -v cap="$max_bytes" '
            { sum += $2; if (sum > cap) print $3 }
        ' | rm_list "$dir"
    fi
    find "$dir" -mindepth 1 -type d -empty -delete
    echo "units cache after prune: $(du -sh "$dir" 2>/dev/null | cut -f1)"
}

prune_toolchain_units() {
    dir=$1 max_kb=${2:-98304}
    [ -d "$dir" ] || return 0
    # Drop SDK, library, and CLI partObjects unit caches (*-O*-part.o, *-unit.o, etc., retained in vok-units-v1)
    # and keep only bin/vok's bootstrap/tool objects (<hash>-part.o, *-whole.o, *-runtime.o, *-runtime-vok.o)
    # bounded by mtime LRU.
    find "$dir" -type f \
        ! \( -name '*-part.o' ! -name '*-*-part.o' \) \
        ! -name '*-whole.o' ! -name '*-runtime.o' ! -name '*-runtime-vok.o' \
        -delete
    prune_units "$dir" "$max_kb"
    # Refresh surviving toolchain unit mtimes so the subsequent prune-build keeps them in vok-v4
    # even on library-only runs where warm did not rebuild the compiler or CLI.
    find "$dir" -type f -exec touch -c {} + 2>/dev/null || true
}

scan_secrets() {
    bin=$1 state=$2 repo=${3:-.}
    valid_tips=""
    tip_count=0
    if [ -f "$state" ]; then
        while IFS= read -r sha; do
            case "$sha" in
                ([0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F])
                    if [ "$(git -C "$repo" cat-file -t "$sha" 2>/dev/null || true)" = commit ]; then
                        valid_tips="$valid_tips $sha"
                        tip_count=$((tip_count + 1))
                    fi ;;
            esac
        done < "$state"
    fi
    if [ "$tip_count" -gt 0 ] && [ "$tip_count" -le 100 ]; then
        # shellcheck disable=SC2086
        pending=$(git -C "$repo" rev-list -n 1 --all --not $valid_tips 2>/dev/null || true)
        if [ -z "$pending" ]; then
            echo "gitleaks: 0 new commits beyond $tip_count verified tips"
        else
            log_opts="--all"
            for sha in $valid_tips; do
                log_opts="$log_opts ^$sha"
            done
            "$bin" git --log-opts="$log_opts" --redact --no-banner "$repo"
        fi
    else
        "$bin" git --log-opts=--all --redact --no-banner "$repo"
    fi
    if [ "${CI_CACHE_UPDATE_TIPS:-0}" = 1 ]; then
        all_tips=$(git -C "$repo" rev-list --no-walk --all 2>/dev/null || true)
        if [ -n "$all_tips" ]; then
            # shellcheck disable=SC2086
            new_tips=$(git -C "$repo" merge-base --independent $all_tips | LC_ALL=C sort -u)
            old_tips=""
            [ -f "$state" ] && old_tips=$(cat "$state")
            if [ "$new_tips" != "$old_tips" ]; then
                mkdir -p "$(dirname "$state")"
                printf '%s\n' "$new_tips" > "$state.tmp.$$"
                mv "$state.tmp.$$" "$state"
            fi
        fi
    fi
}

cmd=${1:-}
case "$cmd" in
    (restore-passes)
        [ $# -eq 3 ] || { echo "usage: ci-cache.sh restore-passes ARCHIVE CACHE_DIR" >&2; exit 2; }
        restore_passes "$2" "$3" ;;
    (pack-passes)
        [ $# -eq 4 ] || { echo "usage: ci-cache.sh pack-passes BEGAN CACHE_DIR OUT_ARCHIVE" >&2; exit 2; }
        pack_passes "$2" "$3" "$4" ;;
    (merge-passes)
        [ $# -eq 4 ] || [ $# -eq 5 ] || [ $# -eq 6 ] || { echo "usage: ci-cache.sh merge-passes PREV_ARCHIVE PARTS_DIR OUT_ARCHIVE [MAX_AGE_MINUTES] [MAX_FILES]" >&2; exit 2; }
        merge_passes "$2" "$3" "$4" "${5:-1440}" "${6:-200000}" ;;
    (prepare-build)
        [ $# -eq 3 ] || { echo "usage: ci-cache.sh prepare-build BEGAN CACHE_DIR" >&2; exit 2; }
        prepare_build "$2" "$3" ;;
    (prune-build)
        [ $# -eq 3 ] || { echo "usage: ci-cache.sh prune-build BEGAN CACHE_DIR" >&2; exit 2; }
        prune_build "$2" "$3" ;;
    (prune-units)
        [ $# -eq 2 ] || [ $# -eq 3 ] || { echo "usage: ci-cache.sh prune-units UNITS_DIR [MAX_KB]" >&2; exit 2; }
        prune_units "$2" "${3:-921600}" ;;
    (prune-toolchain-units)
        [ $# -eq 2 ] || [ $# -eq 3 ] || { echo "usage: ci-cache.sh prune-toolchain-units UNITS_DIR [MAX_KB]" >&2; exit 2; }
        prune_toolchain_units "$2" "${3:-98304}" ;;
    (scan-secrets)
        [ $# -eq 3 ] || [ $# -eq 4 ] || { echo "usage: ci-cache.sh scan-secrets GITLEAKS_BIN STATE_FILE [REPO_DIR]" >&2; exit 2; }
        scan_secrets "$2" "$3" "${4:-.}" ;;
    (*)
        echo "usage: ci-cache.sh restore-passes|pack-passes|merge-passes|prepare-build|prune-build|prune-units|prune-toolchain-units|scan-secrets ..." >&2
        exit 2 ;;
esac
