# Service level objectives

These are portfolio targets, not measured commitments.

| Indicator | Initial target |
|---|---|
| Successful valid inference requests | >= 99.9% over 30 days |
| P95 service latency for demo model | < 50 ms on documented hardware |
| P99 service latency for demo model | < 100 ms on documented hardware |
| Readiness recovery after pod restart | < 30 seconds |
| Critical vulnerability remediation | 7 days or documented exception |

Before publishing results, record CPU, RAM, OS, compiler flags, model version, concurrency and dataset.
