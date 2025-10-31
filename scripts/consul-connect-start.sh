#!/bin/bash
set -e

# Script to start Consul Connect sidecar proxy
SERVICE_NAME=$1
CONFIG_FILE=$2

echo "Starting Consul agent for ${SERVICE_NAME}..."

# Start Consul agent in background
consul agent -config-file=/consul/config/${CONFIG_FILE} &
CONSUL_PID=$!

# Wait for Consul agent to be ready
echo "Waiting for Consul agent to be ready..."
until consul members > /dev/null 2>&1; do
    sleep 1
done

echo "Consul agent ready, registering service..."

# Register service
consul services register /consul/config/${SERVICE_NAME}-service.json

echo "Starting Consul Connect sidecar proxy..."

# Start sidecar proxy
consul connect proxy -sidecar-for ${SERVICE_NAME} &
PROXY_PID=$!

echo "${SERVICE_NAME} Consul Connect setup complete!"
echo "Consul Agent PID: ${CONSUL_PID}"
echo "Sidecar Proxy PID: ${PROXY_PID}"

# Keep script running
wait
