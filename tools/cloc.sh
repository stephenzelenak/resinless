#!/usr/bin/env sh

find ./src/ ./include/ \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) -print | xargs cloc --quiet
find ./src/ ./include/ \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) -print | xargs cloc --hide-rate --by-file

