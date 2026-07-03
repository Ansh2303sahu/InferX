# API contract

## HTTP demonstration transport

### `GET /health`

Returns `200` when the process and active in-memory model are available.

### `GET /metrics`

Returns Prometheus text format.

### `POST /v1/predict`

Required headers:

- `X-Tenant-ID`
- `X-API-Key`

Body: whitespace-separated float32 values. The demo model expects exactly three values.

Responses use JSON and do not echo credentials or inputs.

## Intended production transport

`proto/inference_service.proto` defines the gRPC contract for named tensors, health and model information. The gRPC adapter must add TLS/mTLS or trusted ingress termination, deadlines, message-size limits, cancellation and structured status mapping.
