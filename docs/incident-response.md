# Incident response

Severity is based on confidentiality, integrity and availability impact.

1. **Detect and triage:** confirm the signal, affected tenants/models and start time.
2. **Contain:** revoke keys, isolate deployment, block traffic or roll back signed artifacts.
3. **Preserve evidence:** retain audit events, image digest, SBOM, model digest and relevant configuration.
4. **Eradicate:** patch code/dependency/configuration and rerun all security gates.
5. **Recover:** deploy by immutable digest, validate health and monitor error/latency indicators.
6. **Learn:** document timeline, root cause, control gap and tracked corrective actions.

Never paste secrets or user tensor payloads into public issue trackers.
