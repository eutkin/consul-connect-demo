#ifndef OTEL_HELPER_H
#define OTEL_HELPER_H

#include <string>
#include <map>
#include <random>
#include <sstream>
#include <iomanip>
#include <opentelemetry/trace/provider.h>
#include <opentelemetry/sdk/trace/tracer_provider.h>
#include <opentelemetry/sdk/trace/simple_processor.h>
#include <opentelemetry/exporters/otlp/otlp_grpc_exporter.h>
#include <opentelemetry/sdk/resource/resource.h>
#include <opentelemetry/sdk/resource/semantic_conventions.h>
#include <boost/log/trivial.hpp>

namespace trace_api = opentelemetry::trace;
namespace trace_sdk = opentelemetry::sdk::trace;
namespace otlp = opentelemetry::exporter::otlp;
namespace resource = opentelemetry::sdk::resource;

class OtelHelper {
private:
    static std::string generate_hex_id(size_t length) {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        
        std::stringstream ss;
        for (size_t i = 0; i < length; ++i) {
            ss << std::hex << dis(gen);
        }
        return ss.str();
    }

public:
    // Initialize OpenTelemetry with gRPC exporter
    static void init(const std::string& service_name, const std::string& otlp_endpoint) {
        try {
            otlp::OtlpGrpcExporterOptions opts;
            opts.endpoint = otlp_endpoint;
            opts.use_ssl_credentials = false;
            
            auto exporter = std::unique_ptr<trace_sdk::SpanExporter>(
                new otlp::OtlpGrpcExporter(opts)
            );
            
            auto processor = std::unique_ptr<trace_sdk::SpanProcessor>(
                new trace_sdk::SimpleSpanProcessor(std::move(exporter))
            );
            
            auto resource_attributes = resource::ResourceAttributes{
                {resource::SemanticConventions::kServiceName, service_name}
            };
            auto resource_ptr = resource::Resource::Create(resource_attributes);
            
            auto provider = std::shared_ptr<trace_api::TracerProvider>(
                new trace_sdk::TracerProvider(
                    std::move(processor),
                    resource_ptr
                )
            );
            
            trace_api::Provider::SetTracerProvider(provider);
            
            BOOST_LOG_TRIVIAL(info) << "OpenTelemetry initialized for " << service_name 
                                   << " with endpoint " << otlp_endpoint;
        } catch (const std::exception& e) {
            BOOST_LOG_TRIVIAL(error) << "Failed to initialize OpenTelemetry: " << e.what();
        }
    }
    
    // Generate W3C Trace Context headers
    static std::map<std::string, std::string> generate_trace_context() {
        std::string trace_id = generate_hex_id(32);  // 128-bit trace-id
        std::string span_id = generate_hex_id(16);   // 64-bit span-id
        
        std::map<std::string, std::string> headers;
        headers["traceparent"] = "00-" + trace_id + "-" + span_id + "-01";
        return headers;
    }
    
    // Extract trace context from headers
    static std::pair<std::string, std::string> extract_trace_context(
        const std::map<std::string, std::string>& headers
    ) {
        auto it = headers.find("traceparent");
        if (it != headers.end()) {
            // Parse traceparent: 00-{trace-id}-{span-id}-{flags}
            std::string traceparent = it->second;
            size_t first_dash = traceparent.find('-', 3);
            size_t second_dash = traceparent.find('-', first_dash + 1);
            
            if (first_dash != std::string::npos && second_dash != std::string::npos) {
                std::string trace_id = traceparent.substr(3, first_dash - 3);
                std::string span_id = traceparent.substr(first_dash + 1, second_dash - first_dash - 1);
                return {trace_id, span_id};
            }
        }
        return {"", ""};
    }
    
    // Get tracer instance
    static std::shared_ptr<trace_api::Tracer> get_tracer(const std::string& name) {
        auto provider = trace_api::Provider::GetTracerProvider();
        return provider->GetTracer(name, OPENTELEMETRY_SDK_VERSION);
    }
};

#endif // OTEL_HELPER_H
