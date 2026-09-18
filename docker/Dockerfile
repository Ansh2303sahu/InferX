# syntax=docker/dockerfile:1.7
FROM ubuntu:25.10 AS builder

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build libssl-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .
RUN cmake --preset release \
    && cmake --build --preset release --target inferx-server inferx-cli inferx-model-inspector

FROM ubuntu:25.10 AS runtime
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends libssl3 ca-certificates curl \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --system --gid 10001 inferx \
    && useradd --system --uid 10001 --gid inferx --no-create-home --shell /usr/sbin/nologin inferx

WORKDIR /opt/inferx
COPY --from=builder /src/build/release/inferx-server /usr/local/bin/inferx-server
COPY --from=builder /src/models ./models
USER 10001:10001
EXPOSE 8080
ENV INFERX_TENANT_ID=demo-tenant
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
  CMD ["curl", "--fail", "--silent", "http://127.0.0.1:8080/health"]
ENTRYPOINT ["/usr/local/bin/inferx-server", "/opt/inferx/models/demo.ifx", "8080"]
