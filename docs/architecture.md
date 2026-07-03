# Architecture

## Design goals

1. Keep unsafe inputs at explicit trust boundaries.
2. Separate transport, authentication, model lifecycle and numerical execution.
3. Make limits configurable and fail before uncontrolled allocation.
4. Keep the core testable without a network or cloud platform.
5. Preserve extension points for ONNX, gRPC and specialised kernels.

## Components

### Tensor subsystem

`Shape` validates rank and element counts. `Tensor` owns or shares an aligned `AlignedBuffer` and validates data-type access. `ResourceLimits` caps tensor and model memory. `MemoryArena` is available for the next lifetime-planning milestone.

### Operators

The current CPU backend implements Add, ReLU, Softmax and rank-2 MatMul. Operator errors include the graph node name to support diagnosis without exposing tensor values.

### Graph

A graph contains input, constant and operation nodes. Construction rejects duplicate names and unknown inputs. Validation checks arity and detects cycles using a topological sort.

### Model lifecycle

`ModelLoader` parses the constrained `.ifx` format, validates the graph and calculates a SHA-256 source digest. `ModelRegistry` stores versions under a tenant and model name, with an independently selected active version.

### Security boundary

`InferenceService` authenticates the tenant API key, applies rate limiting, performs tenant-scoped model lookup, executes the graph and emits metrics/audit events. It does not log raw input or output tensors.

### Transport

The included HTTP adapter supports `/health`, `/metrics` and `/v1/predict`. It enforces a 64 KiB request cap and a bounded worker queue. TLS should terminate at an ingress/reverse proxy. The intended long-term transport contract is the protobuf API under `proto/`.

## Data flow

```text
HTTP request
  -> bounded parser
  -> tenant/API-key authentication
  -> tenant rate limiter
  -> active model lookup
  -> graph executor
  -> response conversion
  -> metrics and audit event
```

## Dependency direction

```text
apps/transport -> service -> model/graph/operators/tensor
                         -> security/observability
```

Core numerical code does not depend on HTTP, Kubernetes or CI tooling.
