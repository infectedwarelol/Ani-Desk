#!/bin/sh
[ -n "$ANI_DESK_CAPTURE" ] || exit 1
for prompt; do :; done
{
    printf '%s\n' "$prompt"
    cat
} > "$ANI_DESK_CAPTURE"
exit 0
