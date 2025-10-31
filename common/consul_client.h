#ifndef CONSUL_CLIENT_H
#define CONSUL_CLIENT_H

#include <string>
#include <curl/curl.h>
#include <boost/log/trivial.hpp>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class ConsulClient {
private:
    std::string consul_addr;
    
    static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

public:
    ConsulClient(const std::string& addr) : consul_addr(addr) {}
    
    // Read value from Consul KV
    std::string get_kv(const std::string& key) {
        CURL* curl = curl_easy_init();
        if (!curl) {
            BOOST_LOG_TRIVIAL(error) << "Failed to initialize CURL";
            return "";
        }
        
        std::string url = consul_addr + "/v1/kv/" + key + "?raw";
        std::string response;
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        
        CURLcode res = curl_easy_perform(curl);
        
        if (res != CURLE_OK) {
            BOOST_LOG_TRIVIAL(error) << "Consul KV GET failed: " << curl_easy_strerror(res);
            curl_easy_cleanup(curl);
            return "";
        }
        
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        curl_easy_cleanup(curl);
        
        if (http_code == 200) {
            BOOST_LOG_TRIVIAL(info) << "Read from Consul KV [" << key << "]: " << response;
            return response;
        } else {
            BOOST_LOG_TRIVIAL(error) << "Consul KV returned HTTP " << http_code;
            return "";
        }
    }
};

#endif // CONSUL_CLIENT_H
