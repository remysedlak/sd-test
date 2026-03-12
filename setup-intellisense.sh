#!/bin/bash
# ESP-IDF IntelliSense Setup Script
# Run this after 'idf.py build' to configure VS Code IntelliSense

WORKSPACE_ROOT="${1:-.}"

# Create .vscode directory if it doesn't exist
mkdir -p "$WORKSPACE_ROOT/.vscode"

# Create c_cpp_properties.json
cat > "$WORKSPACE_ROOT/.vscode/c_cpp_properties.json" <<'EOF'
{
    "configurations": [
        {
            "name": "ESP-IDF",
            "compileCommands": "${workspaceFolder}/build/compile_commands.json",
            "intelliSenseMode": "gcc-x64",
            "cStandard": "c11",
            "cppStandard": "c++17"
        }
    ],
    "version": 4
}
EOF

# Update settings.json with C/C++ IntelliSense config
if [ -f "$WORKSPACE_ROOT/.vscode/settings.json" ]; then
    # If settings.json exists, we need to merge (using a Python script for safe JSON merging)
    python3 << 'PYSCRIPT'
import json
import sys

settings_file = sys.argv[1] if len(sys.argv) > 1 else ".vscode/settings.json"
required_settings = {
    "C_Cpp.intelliSenseEngine": "default",
    "C_Cpp.compileCommands": "${workspaceFolder}/build/compile_commands.json",
    "C_Cpp.configurationWarnings": "Disabled",
    "C_Cpp.default.intelliSenseMode": "gcc-x64",
    "C_Cpp.default.cStandard": "c11",
    "C_Cpp.default.cppStandard": "c++17"
}

try:
    with open(settings_file, 'r') as f:
        settings = json.load(f)
except:
    settings = {}

settings.update(required_settings)

with open(settings_file, 'w') as f:
    json.dump(settings, f, indent=4)

print(f"Updated {settings_file}")
PYSCRIPT
    python3 -c "
import json
import sys

settings_file = '$WORKSPACE_ROOT/.vscode/settings.json'
required_settings = {
    'C_Cpp.intelliSenseEngine': 'default',
    'C_Cpp.compileCommands': '\${workspaceFolder}/build/compile_commands.json',
    'C_Cpp.configurationWarnings': 'Disabled',
    'C_Cpp.default.intelliSenseMode': 'gcc-x64',
    'C_Cpp.default.cStandard': 'c11',
    'C_Cpp.default.cppStandard': 'c++17'
}

with open(settings_file, 'r') as f:
    settings = json.load(f)

settings.update(required_settings)

with open(settings_file, 'w') as f:
    json.dump(settings, f, indent=4)

print(f'Updated {settings_file}')
"
else
    # Create new settings.json
    cat > "$WORKSPACE_ROOT/.vscode/settings.json" <<'EOF'
{
    "C_Cpp.intelliSenseEngine": "default",
    "C_Cpp.compileCommands": "${workspaceFolder}/build/compile_commands.json",
    "C_Cpp.configurationWarnings": "Disabled",
    "C_Cpp.default.intelliSenseMode": "gcc-x64",
    "C_Cpp.default.cStandard": "c11",
    "C_Cpp.default.cppStandard": "c++17"
}
EOF
fi

echo "✓ IntelliSense configured for ESP-IDF project"
echo "  - c_cpp_properties.json created"
echo "  - settings.json updated with C/C++ IntelliSense settings"
