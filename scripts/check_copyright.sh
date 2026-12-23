#!/bin/bash
# Copyright (c) 2026 Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT

set -eu
cd "$(dirname "$0")/.."

notice='(^|[^[:alnum:]_])(_{1,3})?Copyright'
year='[0-9]{4}'
owner='Eclipse ThreadX'
rights='(,[[:blank:]]+[Aa]ll rights reserved)?'
markup='([*]{1,3}|_{1,3})([[:space:][:punct:]]|$)'
end="([.]?[[:space:]]*($|-->|[\"'\`]|${markup})|[.][[:space:]])"

if git grep -nIE \
    -e "${notice} [(]c[)] ${year}-present ${owner} [Cc]ontributors${rights}${end}" \
    -e "${notice} [(]C[)] ${year} ${owner} contributors${rights}${end}" \
    -e "${notice} [(]c[)] ${year} ${owner} Contributors${rights}${end}" -- .
then
    echo 'Use "Copyright (c) YYYY Eclipse ThreadX contributors" and keep the original year.' >&2
    exit 1
else
    status=$?
    if [ "$status" -ne 1 ]; then
        exit "$status"
    fi
fi
