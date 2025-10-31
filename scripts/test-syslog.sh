#!/bin/bash

# Test script to send syslog messages to Alloy
ALLOY_HOST=${1:-localhost}
ALLOY_PORT=${2:-514}

echo "Sending test syslog message to ${ALLOY_HOST}:${ALLOY_PORT}"

# Send test message via logger
logger -n ${ALLOY_HOST} -P ${ALLOY_PORT} -t test-daemon "Test syslog message from test script"

echo "Test message sent!"
