#!/bin/bash
set -e

echo "Waiting for Consul to be ready..."
until curl -sf http://consul-server:8500/v1/status/leader > /dev/null; do
    echo "Consul not ready, waiting..."
    sleep 2
done
echo "Consul is ready!"

echo "Waiting for Vault to be ready..."
until curl -sf http://vault-server:8200/v1/sys/health > /dev/null 2>&1; do
    echo "Vault not ready, waiting..."
    sleep 2
done
echo "Vault is ready!"

# Initialize and unseal Vault (dev mode auto-unseals, but we'll handle it properly)
echo "Checking Vault initialization status..."
VAULT_ADDR="http://vault-server:8200"

# Check if Vault is already initialized
INIT_STATUS=$(curl -s ${VAULT_ADDR}/v1/sys/init | jq -r '.initialized')

if [ "$INIT_STATUS" = "false" ]; then
    echo "Initializing Vault..."
    INIT_RESPONSE=$(curl -s -X PUT ${VAULT_ADDR}/v1/sys/init -d '{
        "secret_shares": 1,
        "secret_threshold": 1
    }')
    
    UNSEAL_KEY=$(echo $INIT_RESPONSE | jq -r '.keys[0]')
    ROOT_TOKEN=$(echo $INIT_RESPONSE | jq -r '.root_token')
    
    echo "Unsealing Vault..."
    curl -s -X PUT ${VAULT_ADDR}/v1/sys/unseal -d "{\"key\": \"${UNSEAL_KEY}\"}"
    
    export VAULT_TOKEN=$ROOT_TOKEN
else
    echo "Vault already initialized"
    export VAULT_TOKEN="root"
fi

# Enable KV v2 secrets engine
echo "Enabling KV v2 secrets engine..."
curl -s -X POST -H "X-Vault-Token: ${VAULT_TOKEN}" \
    ${VAULT_ADDR}/v1/sys/mounts/secret \
    -d '{"type": "kv", "options": {"version": "2"}}' || echo "KV engine already enabled"

# Create initial password for Bob
echo "Creating initial password in Vault..."
curl -s -X POST -H "X-Vault-Token: ${VAULT_TOKEN}" \
    ${VAULT_ADDR}/v1/secret/data/bob \
    -d '{"data": {"password": "SecretPass123"}}'

echo "Vault setup complete!"

# Configure Consul KV
echo "Setting up Consul KV configuration..."

# Set message prefix for Bob
curl -s -X PUT http://consul-server:8500/v1/kv/config/bob/message_prefix \
    -d 'MSG_PREFIX:'

# Set upstream port for Alice
curl -s -X PUT http://consul-server:8500/v1/kv/config/alice/upstream_port \
    -d '21000'

echo "Consul KV setup complete!"

# Register Bob service in Consul
echo "Registering Bob service in Consul..."
curl -s -X PUT http://consul-server:8500/v1/agent/service/register -d '{
  "name": "bob",
  "port": 9000,
  "address": "bob-daemon",
  "connect": {
    "sidecar_service": {}
  }
}'

echo "Setup complete! Consul and Vault are configured."
