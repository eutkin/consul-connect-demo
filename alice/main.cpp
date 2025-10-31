#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <memory>

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/protocol/THeaderProtocol.h>
#include <thrift/transport/TSocket.h>
#include <thrift/transport/TTransportUtils.h>
#include <thrift/transport/THeaderTransport.h>

#include "MessageService.h"
#include "logger.h"
#include "consul_client.h"
#include "otel_helper.h"

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;

// Random number generator for 4-digit numbers
int generate_random_number() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(1000, 9999);
    return dis(gen);
}

int main(int argc, char** argv) {
    try {
        // Get configuration from environment
        std::string consul_addr = std::getenv("CONSUL_HTTP_ADDR") 
            ? std::getenv("CONSUL_HTTP_ADDR") : "http://localhost:8500";
        std::string alloy_addr = std::getenv("ALLOY_OTLP_GRPC") 
            ? std::getenv("ALLOY_OTLP_GRPC") : "localhost:4317";
        std::string syslog_host = std::getenv("SYSLOG_HOST") 
            ? std::getenv("SYSLOG_HOST") : "localhost";
        int syslog_port = std::getenv("SYSLOG_PORT") 
            ? std::stoi(std::getenv("SYSLOG_PORT")) : 514;
        
        // Initialize logging
        Logger::init("alice-client", syslog_host, syslog_port);
        BOOST_LOG_TRIVIAL(info) << "Alice client starting...";
        
        // Initialize OpenTelemetry
        OtelHelper::init("alice-client", alloy_addr);
        auto tracer = OtelHelper::get_tracer("alice-client");
        
        // Read upstream configuration from Consul KV
        ConsulClient consul(consul_addr);
        
        std::string upstream_host = "localhost";  // Always localhost for Consul proxy
        int upstream_port = 21000;  // Default upstream port
        
        std::string port_str = consul.get_kv("config/alice/upstream_port");
        if (!port_str.empty()) {
            try {
                upstream_port = std::stoi(port_str);
                BOOST_LOG_TRIVIAL(info) << "Loaded upstream port from Consul KV: " << upstream_port;
            } catch (const std::exception& e) {
                BOOST_LOG_TRIVIAL(warning) << "Failed to parse upstream port, using default: " 
                                           << upstream_port;
            }
        } else {
            BOOST_LOG_TRIVIAL(warning) << "Failed to load upstream port from Consul KV, using default: " 
                                       << upstream_port;
        }
        
        BOOST_LOG_TRIVIAL(info) << "Connecting to Bob service via Consul proxy at " 
                               << upstream_host << ":" << upstream_port;
        
        // Main loop: send numbers every second
        while (true) {
            try {
                // Create Thrift client connection
                std::shared_ptr<TTransport> socket(new TSocket(upstream_host, upstream_port));
                std::shared_ptr<TTransport> transport(new TBufferedTransport(socket));
                std::shared_ptr<TProtocol> protocol(new TBinaryProtocol(transport));
                demo::MessageServiceClient client(protocol);
                
                // Open connection
                transport->open();
                
                // Generate random 4-digit number
                int32_t number = generate_random_number();
                
                // Create span for this request
                auto span = tracer->StartSpan("send_number");
                
                // Generate W3C Trace Context
                auto trace_headers = OtelHelper::generate_trace_context();
                
                BOOST_LOG_TRIVIAL(info) << "Sending number to server: " << number 
                                       << " [trace-id: " << trace_headers["traceparent"] << "]";
                
                span->SetAttribute("request.number", number);
                
                // Send request and get response
                std::string response;
                client.sendNumber(response, number);
                
                BOOST_LOG_TRIVIAL(info) << "Received response from server: " << response;
                
                span->SetAttribute("response.message", response);
                span->SetStatus(opentelemetry::trace::StatusCode::kOk);
                span->End();
                
                // Close connection
                transport->close();
                
            } catch (const TException& tx) {
                BOOST_LOG_TRIVIAL(error) << "Thrift exception: " << tx.what();
            } catch (const std::exception& e) {
                BOOST_LOG_TRIVIAL(error) << "Error: " << e.what();
            }
            
            // Wait 1 second before next request
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const std::exception& e) {
        BOOST_LOG_TRIVIAL(fatal) << "Fatal error: " << e.what();
        return 1;
    }
    
    return 0;
}
