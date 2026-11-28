
# ==========================================
# TradeX - Production Dockerfile
# C++17 Backend + Frontend + SQLite
# ==========================================

# -------- Stage 1: Build --------

FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    libsqlite3-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy backend source
COPY backend/ ./backend/

# Compile TradeX
RUN make -C backend build/tradex


# -------- Stage 2: Runtime --------

FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libsqlite3-0 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy compiled executable
COPY --from=builder /app/backend/build/tradex ./tradex

# Copy frontend assets
COPY frontend/ ./frontend/

# Create persistent database directory
RUN mkdir -p /data

# Application configuration
ENV PORT=8080
ENV DATA_DIR=/data
ENV SEED=20000

# Application port
EXPOSE 8080

# Start TradeX
CMD ["sh", "-c", "exec ./tradex --port ${PORT:-8080} --web /app/frontend --data ${DATA_DIR:-/data} --seed ${SEED:-20000} --no-bench"]
