#ifndef VAULT_CLIENT_H
#define VAULT_CLIENT_H

#include <string>
#include <curl/curl.h>
#include <boost/log/trivial.hpp>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class VaultClient {
private:
    std::string vault_addr;
    std::string vault_token;
    
    static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

public:
    VaultClient(const std::string& addr, const std::string& token) 
        : vault_addr(addr), vault_token(token) {}
    
    // Read secret from Vault
    std::string get_secret(const std::string& path, const std::string& key) {
        CURL* curl = curl_easy_init();
        if (!curl) {
            BOOST_LOG_TRIVIAL(error) << "Failed to initialize CURL";
            return "";
        }
        
        std::string url = vault_addr + "/v1/" + path;
        std::string response;
        
        struct curl_slist* headers = nullptr;
        std::string auth_header = "X-Vault-Token: " + vault_token;
        headers = curl_slist_append(headers, auth_header.c_str());
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        
        CURLcode res = curl_easy_perform(curl);
        
        if (res != CURLE_OK) {
            BOOST_LOG_TRIVIAL(error) << "Vault GET failed: " << curl_easy_strerror(res);
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
            return "";
        }
        
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if (http_code == 200) {
            try {
                json j = json::parse(response);
                std::string value = j["data"]["data"][key];
                BOOST_LOG_TRIVIAL(info) << "Read secret from Vault [" << path << "/" << key << "]";
                return value;
            } catch (const std::exception& e) {
                BOOST_LOG_TRIVIAL(error) << "Failed to parse Vault response: " << e.what();
                return "";
            }
        } else {
            BOOST_LOG_TRIVIAL(error) << "Vault returned HTTP " << http_code;
            return "";
        }
    }
};

#endif // VAULT_CLIENT_H
