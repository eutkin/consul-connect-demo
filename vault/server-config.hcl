ui = true

storage "file" {
  path = "/vault/data"
}

listener "tcp" {
  address     = "0.0.0.0:8200"
  tls_disable = 1
}

api_addr = "http://vault-server:8200"
cluster_addr = "http://vault-server:8201"

# Enable dev mode features for demo
disable_mlock = true
