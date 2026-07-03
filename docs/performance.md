# Performance methodology

Use a Release build and document the machine. Warm the process before recording results.

```bash
cmake --preset release
cmake --build --preset release
./build/release/inferx-matmul-benchmark 128
./build/release/inferx-matmul-benchmark 256
./build/release/inferx-matmul-benchmark 512
```

For the HTTP service, measure throughput and P50/P95/P99 latency across 1, 4, 8, 16 and 32 clients. Keep request bodies and model versions fixed. Compare future changes against a stored baseline and investigate regressions rather than hiding them.
