#!/bin/bash

# Script to rotate password in Vault every 30 seconds
VAULT_ADDR="http://vault-server:8200"
VAULT_TOKEN="root"

echo "Starting password rotation service..."

while true; do
    # Generate new random password
    NEW_PASSWORD="Pass$(date +%s)_$(shuf -i 1000-9999 -n 1)"
    
    echo "Rotating password to: $NEW_PASSWORD"
    
    # Update password in Vault
    curl -s -X POST \
        -H "X-Vault-Token: ${VAULT_TOKEN}" \
        ${VAULT_ADDR}/v1/secret/data/bob \
        -d "{\"data\": {\"password\": \"${NEW_PASSWORD}\"}}"
    
    echo "Password rotated successfully at $(date)"
    
    # Wait 30 seconds
    sleep 30
done
