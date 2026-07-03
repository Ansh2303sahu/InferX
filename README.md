# InferX

**InferX is a secure, production-style C++23 CPU inference service and portfolio project.** It demonstrates systems programming, model execution, SaaS isolation, API security, observability, CI/CD, container hardening, Kubernetes, Terraform and software supply-chain controls in one repository.

> Status: **v0.1 working foundation**. The repository builds and runs end to end using InferX's strict `.ifx` model format. ONNX and gRPC are represented by stable adapter/API contracts but are not falsely claimed as completed integrations. They are the next major implementation milestones.

## Implemented now

- C++23, CMake and Ninja build
- Checked tensor shapes, aligned buffers and resource limits
- Tensor reshape, cloning and typed access
- `Add`, `ReLU`, `Softmax` and cache-friendly `MatMul`
- Directed computation graph validation and topological execution
- Strict text model loader with bounded parsing and SHA-256 integrity digest
- Tenant-scoped, versioned model registry
- High-entropy API-key creation/import, SHA-256 storage and constant-time comparison
- Per-tenant token-bucket rate limiting
- HTTP endpoints for health, metrics and inference
- Bounded worker queue and `std::jthread` thread pool
- Prometheus-format metrics and structured JSON audit events
- Unit/integration tests, sanitiser presets and a parser fuzz target
- Hardened multi-stage Docker image
- Docker Compose, Kubernetes, Helm and Terraform examples
- GitHub Actions for GCC/Clang, CodeQL, sanitizers, fuzzing, dependency review, Trivy, SBOM, signing and provenance

## Architecture

```text
Client
  |
  | HTTP demo transport (gRPC contract in proto/)
  v
+-----------------------------+
| API boundary                |
| request-size limits         |
| tenant ID + API key         |
| rate limiting               |
+-------------+---------------+
              |
              v
+-----------------------------+
| InferenceService            |
| tenant-scoped model lookup  |
| deadline checks             |
| metrics + audit events      |
+-------------+---------------+
              |
              v
+-----------------------------+
| C++23 execution runtime     |
| Graph -> operators -> Tensor|
| checked shapes and buffers  |
+-----------------------------+
```

See [`docs/architecture.md`](docs/architecture.md) and [`docs/threat-model.md`](docs/threat-model.md).

## Build

Requirements:

- Linux or WSL2
- GCC 14+ or a recent Clang with C++23 support
- CMake 3.25+
- Ninja
- OpenSSL 3 development files

Ubuntu/WSL:

```bash
sudo apt-get update
sudo apt-get install -y g++ cmake ninja-build libssl-dev

cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Release build:

```bash
cmake --preset release
cmake --build --preset release
```

## Run local inference

```bash
./build/debug/inferx-cli models/demo.ifx
```

Expected result:

```text
probabilities: 0.977023 0.0229774
```

Inspect a model:

```bash
./build/debug/inferx-model-inspector models/demo.ifx
```

## Run the service

Use a key with at least 32 characters:

```bash
export INFERX_TENANT_ID=demo-tenant
export INFERX_API_KEY='0123456789abcdef0123456789abcdef'
./build/debug/inferx-server models/demo.ifx 8080
```

Health:

```bash
curl http://127.0.0.1:8080/health
```

Inference:

```bash
curl -X POST http://127.0.0.1:8080/v1/predict \
  -H 'X-Tenant-ID: demo-tenant' \
  -H 'X-API-Key: 0123456789abcdef0123456789abcdef' \
  -H 'Content-Type: text/plain' \
  --data '1 2 -1'
```

Metrics:

```bash
curl http://127.0.0.1:8080/metrics
```

The built-in HTTP transport is intentionally small and auditable. It is suitable for local demonstrations and controlled internal deployment behind a trusted TLS ingress. The production roadmap replaces it with the API contract in `proto/inference_service.proto`.

## Model format

`models/demo.ifx`:

```text
INFERX_MODEL 1
name demo_classifier
version 1.0.0
input x 2 1 3
constant weights 2 3 2 0.5 -0.5 1.0 0.25 -0.75 0.5
op matmul logits x weights
op softmax probabilities logits
output probabilities
```

The loader enforces model size, line length, tensor rank, graph node and tensor memory limits before activation.

## Security design

Key controls include:

- Untrusted model and request validation
- Checked size arithmetic and tensor byte limits
- Non-root, read-only containers with dropped capabilities
- Tenant-level model and credential isolation
- API keys stored as digests rather than plaintext
- Bounded queues, request limits and rate limiting
- No tensor payloads in audit logs
- CodeQL, Clang-Tidy, ASan, UBSan, TSan and libFuzzer workflows
- Trivy repository/image scans
- SBOM, keyless image signing and build provenance in releases

The project is **aligned with** secure-development practices; it is not NCSC certified, Cyber Essentials certified or independently audited.

## Test and security commands

```bash
# Standard tests
ctest --preset debug

# Memory and undefined behaviour
cmake --preset asan
cmake --build --preset asan
ctest --preset asan

# Undefined behaviour only
cmake --preset ubsan
cmake --build --preset ubsan
ctest --preset ubsan

# Race detection
cmake --preset tsan
cmake --build --preset tsan
ctest --preset tsan

# Benchmark
./build/release/inferx-matmul-benchmark 256
```

## Docker

```bash
export INFERX_API_KEY='0123456789abcdef0123456789abcdef'
docker compose up --build
```

The image runs as UID/GID `10001`, uses a multi-stage build and supports a read-only root filesystem.

## Current limits

- Four float32 operators are implemented.
- No ONNX protobuf importer is included yet.
- The HTTP demo API accepts a flat whitespace-separated vector rather than the final protobuf tensor schema.
- Dynamic batching, SIMD-specific kernels, JWT/OIDC, PostgreSQL metering and model hot reload remain roadmap items.
- Kubernetes and Terraform definitions are deployment templates and need repository/image details and secrets configured.

These limitations are deliberately explicit so the repository remains credible in interviews.

## Roadmap

### v0.2 — ONNX execution

- ONNX protobuf adapter
- Additional operators: Conv2D, pooling, normalisation, reshape and transpose
- Shape inference and operator allowlisting
- ONNX Runtime numerical comparison
- Model quarantine and health inference before activation

### v0.3 — Production transport and SaaS control plane

- Asynchronous gRPC server
- Dynamic batching and cancellation
- JWT/OIDC and RBAC
- PostgreSQL model metadata and usage metering
- Version activation, rollback and hot reload

### v0.4 — Performance and reliability

- SIMD backend and cache-blocked kernels
- Tensor lifetime planning and memory-arena integration
- Load shedding, SLO alerts and failure injection
- Benchmark regression gates

## CV description after completing the roadmap

**InferX — Secure C++23 AI Inference Platform**  
*C++23, ONNX, gRPC, CMake, Docker, Kubernetes, Terraform, GitHub Actions*

- Engineered a C++23 tensor and computation-graph runtime with checked memory handling, model validation and optimised CPU kernels.
- Built tenant-isolated model serving with cryptographic API keys, rate limiting, bounded concurrency, structured audit logs and Prometheus metrics.
- Automated GCC/Clang builds, tests, CodeQL, sanitizers, fuzzing, dependency review, container scanning, SBOM generation, image signing and provenance.
- Packaged the service as a hardened non-root container with Kubernetes, Helm and Terraform deployment assets.

Add performance numbers only after measuring them on your own hardware.
