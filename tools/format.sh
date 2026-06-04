#!/usr/bin/env sh

SEARCH_DIRS="src include"

find $SEARCH_DIRS -type f \( -name "*.cpp" -o -name "*.h" \) | while read -r file; do
    echo "Formatting $file"
    clang-format -style=file -i "$file"
done

echo "Formatting complete!"
