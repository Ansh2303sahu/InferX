# ADR 002: Keep the core transport neutral

Status: accepted.

The runtime and service layer do not depend on HTTP or gRPC. A small HTTP adapter supports the demonstration, while the protobuf contract defines the intended production transport. This keeps numerical tests fast and permits transport replacement without rewriting execution code.
