#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <memory>
#include <map>

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/protocol/THeaderProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>
#include <thrift/transport/THeaderTransport.h>

#include "MessageService.h"
#include "logger.h"
#include "consul_client.h"
#include "vault_client.h"
#include "otel_helper.h"

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;

// Global state for configuration
std::atomic<bool> running(true);
std::string current_password = "default_password";
std::string message_prefix = "PREFIX";

// Thread-safe password updater
void password_rotation_thread(const std::string& vault_addr, const std::string& vault_token) {
    VaultClient vault(vault_addr, vault_token);
    
    while (running) {
        try {
            std::string new_password = vault.get_secret("secret/data/bob", "password");
            if (!new_password.empty() && new_password != current_password) {
                current_password = new_password;
                BOOST_LOG_TRIVIAL(info) << "Password rotated from Vault: " << current_password;
            }
        } catch (const std::exception& e) {
            BOOST_LOG_TRIVIAL(error) << "Failed to rotate password: " << e.what();
        }
        
        // Sleep for 30 seconds
        std::this_thread::sleep_for(std::chrono::seconds(30));
    }
}

class MessageServiceHandler : virtual public demo::MessageServiceIf {
private:
    std::shared_ptr<opentelemetry::trace::Tracer> tracer_;
    
public:
    MessageServiceHandler() {
        tracer_ = OtelHelper::get_tracer("bob-server");
    }
    
    void sendNumber(std::string& _return, const int32_t number) override {
        BOOST_LOG_TRIVIAL(info) << "Received number from client: " << number;
        
        // Extract trace context from Thrift headers
        // Note: In real implementation, we'd extract from THeaderTransport
        // For now, we'll create a span
        auto span = tracer_->StartSpan("handle_request");
        
        try {
            // Construct response: prefix + password
            _return = message_prefix + current_password;
            
            BOOST_LOG_TRIVIAL(info) << "Sending response to client: " << _return;
            
            span->SetAttribute("request.number", number);
            span->SetAttribute("response.length", static_cast<int>(_return.length()));
            span->SetStatus(opentelemetry::trace::StatusCode::kOk);
            
        } catch (const std::exception& e) {
            BOOST_LOG_TRIVIAL(error) << "Error handling request: " << e.what();
            span->SetStatus(opentelemetry::trace::StatusCode::kError, e.what());
            throw;
        }
        
        span->End();
    }
};

int main(int argc, char** argv) {
    try {
        // Get configuration from environment
        std::string consul_addr = std::getenv("CONSUL_HTTP_ADDR") 
            ? std::getenv("CONSUL_HTTP_ADDR") : "http://localhost:8500";
        std::string vault_addr = std::getenv("VAULT_ADDR") 
            ? std::getenv("VAULT_ADDR") : "http://localhost:8200";
        std::string vault_token = std::getenv("VAULT_TOKEN") 
            ? std::getenv("VAULT_TOKEN") : "root";
        std::string alloy_addr = std::getenv("ALLOY_OTLP_GRPC") 
            ? std::getenv("ALLOY_OTLP_GRPC") : "localhost:4317";
        std::string syslog_host = std::getenv("SYSLOG_HOST") 
            ? std::getenv("SYSLOG_HOST") : "localhost";
        int syslog_port = std::getenv("SYSLOG_PORT") 
            ? std::stoi(std::getenv("SYSLOG_PORT")) : 514;
        
        // Initialize logging
        Logger::init("bob-server", syslog_host, syslog_port);
        BOOST_LOG_TRIVIAL(info) << "Bob server starting...";
        
        // Initialize OpenTelemetry
        OtelHelper::init("bob-server", alloy_addr);
        
        // Read configuration from Consul KV
        ConsulClient consul(consul_addr);
        std::string prefix = consul.get_kv("config/bob/message_prefix");
        if (!prefix.empty()) {
            message_prefix = prefix;
            BOOST_LOG_TRIVIAL(info) << "Loaded message prefix from Consul KV: " << message_prefix;
        } else {
            BOOST_LOG_TRIVIAL(warning) << "Failed to load prefix from Consul KV, using default: " 
                                       << message_prefix;
        }
        
        // Read initial password from Vault
        VaultClient vault(vault_addr, vault_token);
        std::string initial_password = vault.get_secret("secret/data/bob", "password");
        if (!initial_password.empty()) {
            current_password = initial_password;
            BOOST_LOG_TRIVIAL(info) << "Loaded initial password from Vault";
        } else {
            BOOST_LOG_TRIVIAL(warning) << "Failed to load password from Vault, using default";
        }
        
        // Start password rotation thread
        std::thread rotation_thread(password_rotation_thread, vault_addr, vault_token);
        
        // Create Thrift server
        int port = 9000;
        BOOST_LOG_TRIVIAL(info) << "Starting Thrift server on port " << port;
        
        std::shared_ptr<MessageServiceHandler> handler(new MessageServiceHandler());
        std::shared_ptr<TProcessor> processor(new demo::MessageServiceProcessor(handler));
        std::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
        std::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
        std::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());
        
        TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);
        
        BOOST_LOG_TRIVIAL(info) << "Bob server ready and listening on port " << port;
        
        // Run server (blocking)
        server.serve();
        
        // Cleanup
        running = false;
        if (rotation_thread.joinable()) {
            rotation_thread.join();
        }
        
        BOOST_LOG_TRIVIAL(info) << "Bob server stopped";
        
    } catch (const std::exception& e) {
        BOOST_LOG_TRIVIAL(fatal) << "Fatal error: " << e.what();
        return 1;
    }
    
    return 0;
}
