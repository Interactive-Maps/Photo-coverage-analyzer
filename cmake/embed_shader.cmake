file(READ "${INPUT_FILE}" SHADER_CONTENT)

# Escape backslashes and quotes
string(REPLACE "\\" "\\\\" SHADER_CONTENT "${SHADER_CONTENT}")
string(REPLACE "\"" "\\\"" SHADER_CONTENT "${SHADER_CONTENT}")

# Extract variable name from filename
get_filename_component(VAR_NAME "${INPUT_FILE}" NAME)
string(REPLACE "." "_" VAR_NAME "${VAR_NAME}")

set(OUTPUT_CONTENT "const char* ${VAR_NAME} = R\"(${SHADER_CONTENT})\";\n")

file(WRITE "${OUTPUT_FILE}" "${OUTPUT_CONTENT}")
