# Multi-stage build for High-Performance C++ Search Engine
# Stage 1: Build the C++ executable
FROM gcc:13 AS builder

WORKDIR /app

# Copy C++ source files and dataset
COPY main.cpp search_engine.hpp trie.hpp bk_tree.hpp lru_cache.hpp qwerty_spatial.hpp http_server.hpp ./
COPY dataset.txt ./

# Compile C++ application with maximum optimization (-O3) and POSIX threading (-pthread)
RUN g++ -O3 -std=c++20 -pthread main.cpp -o auto_search_engine

# Stage 2: Lightweight runtime image
FROM ubuntu:22.04

WORKDIR /app

# Install runtime dependencies
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Copy compiled binary and dataset from builder stage
COPY --from=builder /app/auto_search_engine .
COPY --from=builder /app/dataset.txt .

# Expose HTTP REST API port
EXPOSE 8080

# Run the C++ server natively
CMD ["sh", "-c", "echo 2 | ./auto_search_engine"]
