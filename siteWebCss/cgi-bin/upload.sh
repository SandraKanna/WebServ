#!/bin/bash

# Directorio de destino para almacenar los archivos cargados
UPLOAD_DIR="./siteWebCss/medias"
mkdir -p "$UPLOAD_DIR"  # Crea el directorio si no existe

# Extract boundary from Content-Type
BOUNDARY=$(echo "$CONTENT_TYPE" | sed -e 's/^.*boundary=//')

# Read file from the body of the POST request
TEMP_FILE=$(mktemp)
cat > "$TEMP_FILE"

# Use awk to extract the file content between boundaries
FILE_CONTENT=$(awk -v boundary="--$BOUNDARY" 'BEGIN {RS=boundary} /filename/ {getline; print $0}' "$TEMP_FILE")

# Extract file name
FILE_NAME=$(echo "$FILE_CONTENT" | grep -oP 'filename=".*?"' | sed 's/filename="//g' | sed 's/"//g')

# Ensure we get the file data (after headers)
FILE_DATA=$(echo "$FILE_CONTENT" | sed -n '/^$/,$p' | sed '1d')

# Save the file to the designated directory
if echo "$FILE_DATA" > "$UPLOAD_DIR/$FILE_NAME"; then
    echo ""
    echo "<html><body><h1>File uploaded successfully!</h1></body></html>"
    echo "<html><body><a href="/index.html">Home</a></body></html>"
else
    echo ""
    echo "<html><body><h1>Error uploading file</h1></body></html>"
    echo "<html><body><a href="/index.html">Home</a></body></html>"
fi

# Clean up
rm -f "$TEMP_FILE"
