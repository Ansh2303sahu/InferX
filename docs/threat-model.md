# Threat model

## Scope

The scope is the InferX process, model files, API requests, container image, CI pipeline and deployment configuration. The sample project does not claim to secure the host, cluster or external identity provider.

## Assets

- Model weights and versions
- Inference availability and integrity
- Tenant credentials and boundaries
- Build and release artifacts
- Audit events and operational metrics

## Trust boundaries

1. Model file entering `ModelLoader`
2. HTTP bytes entering the request parser
3. Tenant and API-key headers entering authentication
4. Container image entering a deployment environment
5. Pull-request code and third-party Actions entering CI

## Threats and controls

| Threat | Primary controls | Remaining risk |
|---|---|---|
| Malformed model causes overflow or allocation exhaustion | checked arithmetic, model/tensor/rank/node limits, strict grammar, fuzz target | more operators create more parser surface |
| Oversized HTTP request causes memory exhaustion | 64 KiB hard cap, bounded queue, rate limiting | slow-client protection needs proxy timeouts |
| Cross-tenant model access | tenant-scoped registry and API-key store, negative tests | control-plane persistence is not implemented |
| API-key disclosure | digest-only storage, no key logging in audit events, environment/Kubernetes Secret | demo key can be visible in shell history |
| Timing attack on digest comparison | OpenSSL constant-time comparison | tenant/key-count lookup behaviour is not fully constant-time |
| Model tampering | SHA-256 digest recorded on load | signature verification is a roadmap feature |
| Container breakout | non-root, read-only root, no privilege escalation, dropped capabilities, seccomp | kernel/container-runtime vulnerabilities remain external risks |
| Supply-chain compromise | dependency review, CodeQL, Trivy, SBOM, signing, provenance | workflow actions use major/version tags; pinning immutable SHAs is recommended before real deployment |
| Sensitive data in logs | payloads excluded, small structured audit schema | detail fields must remain reviewed as features expand |

## Abuse cases to test

- Negative and excessive Content-Length
- Unknown model directives and operators
- Tensor dimensions that overflow multiplication
- Missing API headers and cross-tenant keys
- Rate-limit exhaustion
- Invalid input shapes
- Interrupted model activation
- Vulnerable dependency introduced in a pull request
