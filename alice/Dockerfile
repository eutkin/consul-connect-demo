# Multi-stage build for Alice client daemon
FROM rockylinux:9 AS builder

# Install build dependencies
RUN dnf install -y \
    gcc-c++ \
    make \
    cmake \
    git \
    wget \
    openssl-devel \
    autoconf \
    automake \
    libtool \
    bison \
    flex \
    && dnf clean all

# Install Apache Thrift from source
WORKDIR /tmp

RUN wget https://archives.boost.io/release/1.89.0/source/boost_1_89_0.tar.gz && \
    tar -xzf boost_1_89_0.tar.gz && \
    cd boost_1_89_0 && \
    ./bootstrap.sh --prefix=/usr/local && \
    ./b2 install -j$(nproc) --with-log --with-system --with-thread --with-date_time --with-filesystem --with-regex --with-chrono --with-atomic && \
    ldconfig


RUN wget https://archive.apache.org/dist/thrift/0.19.0/thrift-0.19.0.tar.gz && \
    tar -xzf thrift-0.19.0.tar.gz && \
    cd thrift-0.19.0 && \
    ./configure --without-python --without-java --without-go --without-nodejs && \
    make -j$(nproc) && \
    make install && \
    ldconfig

# Install nlohmann-json
RUN mkdir -p /usr/local/include/nlohmann && \
    wget https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp -O /usr/local/include/nlohmann/json.hpp

# Install gRPC and OpenTelemetry C++ SDK
WORKDIR /tmp
RUN git clone --recurse-submodules -b v1.54.0 --depth 1 https://github.com/grpc/grpc && \
    cd grpc && \
    mkdir -p cmake/build && \
    cd cmake/build && \
    cmake -DgRPC_INSTALL=ON \
          -DgRPC_BUILD_TESTS=OFF \
          -DCMAKE_INSTALL_PREFIX=/usr/local \
          ../.. && \
    make -j$(nproc) && \
    make install && \
    ldconfig

RUN git clone --recurse-submodules -b v1.14.2 --depth 1 https://github.com/open-telemetry/opentelemetry-cpp && \
    cd opentelemetry-cpp && \
    mkdir build && \
    cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX=/usr/local \
          -DWITH_OTLP_GRPC=ON \
          -DWITH_OTLP_HTTP=OFF \
          -DBUILD_TESTING=OFF \
          -DWITH_EXAMPLES=OFF \
          .. && \
    make -j$(nproc) && \
    make install && \
    ldconfig

# Copy source code
WORKDIR /app
COPY thrift/ /app/thrift/
COPY common/ /app/common/
COPY alice/ /app/alice/

# Build Alice client
WORKDIR /app/alice
RUN mkdir -p build && cd build && \
    cmake .. && make -j$(nproc)

# Final runtime image
FROM rockylinux:9

# Install runtime dependencies
RUN dnf install -y \
    libstdc++ \
    openssl-libs && dnf clean all

# Copy compiled binary and libraries
COPY --from=builder /usr/local/lib64/ /usr/local/lib64/
COPY --from=builder /usr/local/lib/ /usr/local/lib/
COPY --from=builder /app/alice/build/alice_client /usr/local/bin/alice_client

# Update library cache
RUN ldconfig

# Run Alice client
CMD ["/usr/local/bin/alice_client"]
