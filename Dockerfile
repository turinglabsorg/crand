# Random Number Generator API - Docker Image
# Uses Debian for better package availability

FROM debian:bookworm-slim AS builder

# Install build dependencies
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc \
    make \
    libulfius-dev \
    libjansson-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

# Copy source files
COPY random_api.c .

# Compile the API server
RUN gcc -o random_api random_api.c -lulfius -ljansson -Wall -O2

# Stage 2: Runtime (slim image)
FROM debian:bookworm-slim

# Install runtime dependencies only
RUN apt-get update && apt-get install -y --no-install-recommends \
    libulfius2.7 \
    libjansson4 \
    wget \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy compiled binary from builder
COPY --from=builder /build/random_api .

# Expose the default port
EXPOSE 8080

# Health check
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
    CMD wget -q --spider http://localhost:8080/health || exit 1

# Run the API server
ENTRYPOINT ["./random_api"]
CMD ["-p", "8080"]
