# Deployment Guide

## Prerequisites

- Docker 20.10+
- Docker Compose 2.0+
- At least 8GB RAM
- 20GB free disk space

## Quick Start

1. **Build all images:**
   \`\`\`bash
   make build
   \`\`\`

2. **Start the system:**
   \`\`\`bash
   make up
   \`\`\`

3. **Wait for initialization (30-60 seconds)**

4. **View logs:**
   \`\`\`bash
   # Alice daemon logs
   make alice
   
   # Bob daemon logs
   make bob
   
   # All logs
   make logs
   \`\`\`

## Architecture Overview

### Network Topology

The system emulates 3 virtual machines using isolated Docker networks:

- **consul-vault-net (172.20.0.0/24)**: Consul Server + Vault Server
- **alice-net (172.21.0.0/24)**: Alice daemon + sidecar services
- **bob-net (172.22.0.0/24)**: Bob daemon + sidecar services

### Service Flow

1. **Alice** generates random 4-digit numbers every second
2. **Alice** sends request to `localhost:21000` (local Consul proxy)
3. **Alice's Consul proxy** forwards to **Bob's Consul proxy** via Service Mesh (mTLS)
4. **Bob's Consul proxy** forwards to **Bob daemon** on port 9000
5. **Bob** reads prefix from Consul KV and password from Vault
6. **Bob** responds with `prefix + password`
7. **Alice** receives response and logs it

### Observability

- **Logs**: Sent via syslog to Grafana Alloy (UDP 514)
- **Traces**: Sent via OpenTelemetry gRPC to Grafana Alloy (port 4317)
- **W3C Trace Context**: Propagated through Thrift headers

## Verification

### Check Consul UI
Open http://localhost:8500 and verify:
- Bob service is registered
- Alice service is registered
- Both services show healthy

### Check Vault
\`\`\`bash
make vault
\`\`\`

### Check Password Rotation
\`\`\`bash
docker-compose logs password-rotator
\`\`\`
You should see password updates every 30 seconds.

### Check Communication
\`\`\`bash
# Alice logs should show:
# - "Sending number to server: XXXX"
# - "Received response from server: MSG_PREFIX:SecretPassXXX"

make alice

# Bob logs should show:
# - "Received number from client: XXXX"
# - "Sending response to client: MSG_PREFIX:SecretPassXXX"

make bob
\`\`\`

## Troubleshooting

### Services not starting
\`\`\`bash
docker-compose ps
docker-compose logs
\`\`\`

### Consul Connect issues
\`\`\`bash
# Check Consul members
docker-compose exec consul-server consul members

# Check service registration
curl http://localhost:8500/v1/catalog/services
\`\`\`

### Vault issues
\`\`\`bash
# Check Vault status
docker-compose exec vault-server vault status

# Check secrets
docker-compose exec vault-server vault kv get secret/bob
\`\`\`

## Cleanup

\`\`\`bash
make clean
\`\`\`

This will remove all containers, volumes, and networks.
