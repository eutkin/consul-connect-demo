pid_file = "/tmp/vault-agent.pid"

vault {
  address = "http://vault-server:8200"
}

auto_auth {
  method {
    type = "token_file"
    config = {
      token_file_path = "/vault/token"
    }
  }

  sink {
    type = "file"
    config = {
      path = "/vault/sink"
    }
  }
}

template {
  source      = "/vault/templates/password.tpl"
  destination = "/vault/secrets/password"
  command     = "echo 'Password updated'"
}
