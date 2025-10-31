#ifndef LOGGER_H
#define LOGGER_H

#include <boost/log/core.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/sinks/text_ostream_backend.hpp>
#include <boost/log/sinks/syslog_backend.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/sources/severity_logger.hpp>
#include <boost/log/sources/record_ostream.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <string>

namespace logging = boost::log;
namespace sinks = boost::log::sinks;
namespace keywords = boost::log::keywords;

class Logger {
public:
    static void init(const std::string& daemon_name, const std::string& syslog_host = "localhost", int syslog_port = 514) {
        logging::add_common_attributes();
        
        // Console sink for stdout
        logging::add_console_log(
            std::cout,
            keywords::format = "[%TimeStamp%] [%Severity%] [" + daemon_name + "] %Message%"
        );
        
        // Syslog sink for Grafana Alloy
        try {
            auto syslog_backend = boost::make_shared<sinks::syslog_backend>(
                keywords::facility = sinks::syslog::user,
                keywords::use_impl = sinks::syslog::udp_socket_based
            );
            
            syslog_backend->set_target_address(syslog_host, syslog_port);
            
            typedef sinks::synchronous_sink<sinks::syslog_backend> sink_t;
            auto syslog_sink = boost::make_shared<sink_t>(syslog_backend);
            
            syslog_sink->set_formatter(
                logging::expressions::stream
                    << "[" << daemon_name << "] "
                    << logging::trivial::severity << ": "
                    << logging::expressions::smessage
            );
            
            logging::core::get()->add_sink(syslog_sink);
            
            BOOST_LOG_TRIVIAL(info) << "Syslog sink initialized: " << syslog_host << ":" << syslog_port;
        } catch (const std::exception& e) {
            BOOST_LOG_TRIVIAL(error) << "Failed to initialize syslog sink: " << e.what();
        }
    }
};

#endif // LOGGER_H
