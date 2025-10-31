{{ with secret "secret/data/bob" }}{{ .Data.data.password }}{{ end }}
