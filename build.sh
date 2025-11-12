#!/bin/bash

set -e

echo "Building qvac-lib-infer-bergamot..."

# Generate CMake build files
bare-make generate

# Build the project
bare-make build

# Install the built addon
bare-make install

echo "Build complete!"
