# Consul Demo System

Демонстрационная система для возможностей Consul с двумя C++ демонами, работающими через Apache Thrift.

## Архитектура

- **Alice (клиент)**: Генерирует случайные 4-значные числа и отправляет их на сервер через Consul Service Mesh
- **Bob (сервер)**: Принимает числа и отвечает паролем из Vault с префиксом из Consul KV
- **Consul**: Service Discovery, Service Mesh (Connect), Configuration (KV)
- **Vault**: Хранение секретов с ротацией каждые 30 секунд
- **Grafana Alloy**: Сбор логов через syslog и трейсов через OpenTelemetry

## Сетевая топология

Система эмулирует 3 виртуальные машины через изолированные Docker сети:
- `alice-net`: Alice + Consul Agent + Vault Agent + Alloy
- `bob-net`: Bob + Consul Agent + Vault Agent + Alloy
- `consul-vault-net`: Consul Server + Vault Server

## Запуск

\`\`\`bash
docker-compose up --build
\`\`\`

## Компоненты

- C++ 17
- Apache Thrift
- Boost 1.89 (Boost.Log v2)
- OpenTelemetry C++ SDK
- Consul (latest)
- Vault (latest)
- Grafana Alloy (latest)
