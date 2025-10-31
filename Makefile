.PHONY: help build up down logs clean test

help:
	@echo "Consul Demo System - Makefile Commands"
	@echo "======================================="
	@echo "make build    - Build all Docker images"
	@echo "make up       - Start all services"
	@echo "make down     - Stop all services"
	@echo "make logs     - Show logs from all services"
	@echo "make clean    - Remove all containers, volumes, and images"
	@echo "make test     - Run system tests"
	@echo "make alice    - Show Alice daemon logs"
	@echo "make bob      - Show Bob daemon logs"
	@echo "make consul   - Open Consul UI (http://localhost:8500)"
	@echo "make vault    - Show Vault status"

build:
	@echo "Building Docker images..."
	docker-compose build

up:
	@echo "Starting Consul Demo System..."
	docker-compose up -d
	@echo ""
	@echo "System is starting up. Wait 30 seconds for all services to be ready."
	@echo "Consul UI: http://localhost:8500"
	@echo "Vault UI: http://localhost:8200"
	@echo ""
	@echo "To view logs:"
	@echo "  make alice  - Alice daemon logs"
	@echo "  make bob    - Bob daemon logs"

down:
	@echo "Stopping all services..."
	docker-compose down

logs:
	docker-compose logs -f

alice:
	@echo "Alice daemon logs:"
	docker-compose logs -f alice-daemon

bob:
	@echo "Bob daemon logs:"
	docker-compose logs -f bob-daemon

consul:
	@echo "Opening Consul UI..."
	@which xdg-open > /dev/null && xdg-open http://localhost:8500 || open http://localhost:8500 || echo "Please open http://localhost:8500 in your browser"

vault:
	@echo "Vault status:"
	docker-compose exec vault-server vault status

clean:
	@echo "Cleaning up..."
	docker-compose down -v
	docker system prune -f

test:
	@echo "Running system tests..."
	@echo "1. Checking Consul..."
	@curl -s http://localhost:8500/v1/status/leader && echo "✓ Consul is running" || echo "✗ Consul is not running"
	@echo ""
	@echo "2. Checking Vault..."
	@curl -s http://localhost:8200/v1/sys/health && echo "✓ Vault is running" || echo "✗ Vault is not running"
	@echo ""
	@echo "3. Checking Bob service registration..."
	@curl -s http://localhost:8500/v1/catalog/service/bob | jq -r '.[0].ServiceName' && echo "✓ Bob is registered" || echo "✗ Bob is not registered"
	@echo ""
	@echo "4. Checking Alice daemon logs for successful requests..."
	@docker-compose logs alice-daemon | grep -q "Received response" && echo "✓ Alice is sending requests" || echo "✗ Alice is not sending requests"
