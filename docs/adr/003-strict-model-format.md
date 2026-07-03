# ADR 003: Start with a strict model format

Status: accepted for v0.1, superseded when ONNX support is complete.

A small line-oriented format makes validation, fuzzing and review achievable before introducing the much larger ONNX protobuf surface. The model abstraction and loader boundary are designed for an ONNX adapter.
