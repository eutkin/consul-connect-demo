cmake_minimum_required(VERSION 3.10)
project(alice_client)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(Boost 1.89 REQUIRED COMPONENTS log log_setup system thread)
find_package(Thrift REQUIRED)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(opentelemetry-cpp REQUIRED)

# Generate Thrift files
set(THRIFT_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/gen-cpp)
file(MAKE_DIRECTORY ${THRIFT_GEN_DIR})

add_custom_command(
    OUTPUT ${THRIFT_GEN_DIR}/MessageService.cpp
           ${THRIFT_GEN_DIR}/MessageService.h
           ${THRIFT_GEN_DIR}/message_types.cpp
           ${THRIFT_GEN_DIR}/message_types.h
    COMMAND thrift --gen cpp -out ${THRIFT_GEN_DIR} ${CMAKE_SOURCE_DIR}/../thrift/message.thrift
    DEPENDS ${CMAKE_SOURCE_DIR}/../thrift/message.thrift
    COMMENT "Generating Thrift C++ files"
)

add_executable(alice_client 
    main.cpp
    ${THRIFT_GEN_DIR}/MessageService.cpp
    ${THRIFT_GEN_DIR}/message_types.cpp
)

target_include_directories(alice_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
    ${THRIFT_GEN_DIR}
    ${Boost_INCLUDE_DIRS}
    ${CURL_INCLUDE_DIRS}
)

target_link_libraries(alice_client
    ${Boost_LIBRARIES}
    ${THRIFT_LIBRARIES}
    ${CURL_LIBRARIES}
    OpenSSL::SSL
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    opentelemetry-cpp::trace
    opentelemetry-cpp::otlp_grpc_exporter
    pthread
)
