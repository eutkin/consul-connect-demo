#!/bin/bash

# Test script to verify OTLP endpoint is accessible
ALLOY_HOST=${1:-localhost}
ALLOY_PORT=${2:-4317}

echo "Testing OTLP gRPC endpoint at ${ALLOY_HOST}:${ALLOY_PORT}"

# Use grpcurl to test if endpoint is accessible
if command -v grpcurl &> /dev/null; then
    grpcurl -plaintext ${ALLOY_HOST}:${ALLOY_PORT} list
else
    echo "grpcurl not installed, using nc to test port"
    nc -zv ${ALLOY_HOST} ${ALLOY_PORT}
fi
