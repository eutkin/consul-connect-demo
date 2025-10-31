# Init container for setting up Consul and Vault
FROM registry.access.redhat.com/ubi8/ubi-minimal:latest

RUN microdnf install -y curl jq && microdnf clean all

COPY init/setup.sh /setup.sh
RUN chmod +x /setup.sh

CMD ["/setup.sh"]
