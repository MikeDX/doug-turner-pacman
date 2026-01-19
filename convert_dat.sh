#!/bin/bash
# Convert .dat files to .o files by creating C wrappers

DAT_FILE="$1"
OUTPUT_C="$2"
SYMBOL_NAME=$(basename "$DAT_FILE" .dat)
FILE_SIZE=$(stat -f%z "$DAT_FILE" 2>/dev/null || stat -c%s "$DAT_FILE" 2>/dev/null || wc -c < "$DAT_FILE")

# Create C file that embeds the binary data
cat > "$OUTPUT_C" <<EOF
/* Auto-generated from $DAT_FILE */
#include <stdint.h>

// Export symbols matching BINARY_SYMBOLS macro
// The code uses &binary_${SYMBOL_NAME}_dat_start, so we make it an array
// (taking address of array gives pointer to first element)
const uint8_t binary_${SYMBOL_NAME}_dat_start[] = {
EOF

# Convert binary to C array using xxd
if command -v xxd >/dev/null 2>&1; then
    # Use xxd to generate C array, then extract just the array data
    TEMP_VAR=$(xxd -i < "$DAT_FILE" | head -1 | sed 's/.*= //; s/\[.*//')
    xxd -i < "$DAT_FILE" | grep -v "^${TEMP_VAR}_len" | grep -v "^unsigned" | sed 's/^  //' >> "$OUTPUT_C"
else
    # Fallback: use od to convert to hex, then format as C array
    od -An -tx1 -v "$DAT_FILE" | \
        sed 's/^[[:space:]]*//; s/[[:space:]]\{1,\}/, 0x/g; s/^/  0x/; s/$/,/' >> "$OUTPUT_C"
fi

cat >> "$OUTPUT_C" <<EOF
};

const int binary_${SYMBOL_NAME}_dat_size = ${FILE_SIZE};
EOF

