#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 3mdeb <contact@3mdeb.com>
#
# SPDX-License-Identifier: Apache-2.0

REPO_ROOT=$(git rev-parse --show-toplevel)


BLOB_NAME="${BLOB_NAME:?}"
BLOB_METHOD="${BLOB_METHOD:?}"
BLOB_URL="${BLOB_URL:?}"

BLOB_PATH="${BLOB_PATH:-}"
BLOB_PATH="${REPO_ROOT}/${BLOB_PATH}"

ref_override="BLOB_REF_${BLOB_NAME}"
BLOB_REF="${!ref_override:-${BLOB_REF:-}}"

function die { # $1: msg
    printf "$1\n" >&2
    exit 1
}

function retry { # $@: command
    for _ in 1 2 3 4; do
        "$@" && return
        echo "Fetching ${BLOB_NAME} blobs failed, retrying in 10s" >&2
        sleep 10
    done
    "$@"
}

function cmd_clone {
    [[ -n "$BLOB_REF" ]] || die "BLOB_REF required for BLOB_METHOD=clone"
    url="$BLOB_URL"
    if [ -n "${BLOB_TOKEN:-}" ]; then
        url="${url/#https:\/\//https://ci:${BLOB_TOKEN}@}"
    else
        url="${url/#https:\/\/git.3mdeb.com\//ssh://git@git.3mdeb.com:2222/}"
        export GIT_SSH_COMMAND="ssh -o StrictHostKeyChecking=accept-new"
    fi

    mkdir -p "$BLOB_PATH"
    git -C "$BLOB_PATH" init -q
    retry git -C "$BLOB_PATH" fetch -q --depth 1 "$url" "$BLOB_REF"
    git -C "$BLOB_PATH" checkout -q FETCH_HEAD
}

function cmd_get_unzip {
    zip="$(mktemp --suffix=.zip)"
    trap 'rm -f "$zip"' EXIT
    retry curl -fsSL -o "$zip" "$BLOB_URL"
    mkdir -p "$BLOB_PATH"
    unzip -q -j -o "$zip" -d "$BLOB_PATH"
}

function cmd_get {
    retry curl -fsSL -o "$BLOB_PATH" "$BLOB_URL"
}

rm -rf "$BLOB_PATH"

case "$BLOB_METHOD" in
    clone)
        cmd_clone;
    ;;
    cmd_get_unzip)
        cmd_get_unzip;
    ;;
    get)
        cmd_get;
    ;;
    *)
        die "Unknown method $BLOB_METHOD";
    ;;
esac

