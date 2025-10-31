# Custom Grafana Alloy image with syslog support
FROM grafana/alloy:latest

# Copy configuration files
COPY alloy/*.alloy /etc/alloy/

# Expose ports
EXPOSE 514/udp
EXPOSE 4317

# Run Alloy with configuration
ENTRYPOINT ["/bin/alloy"]
CMD ["run", "/etc/alloy/config.alloy", "--server.http.listen-addr=0.0.0.0:12345", "--storage.path=/var/lib/alloy/data"]
