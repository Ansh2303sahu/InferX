# Security controls

## Secure development

- Threat model and security-impact section in pull requests
- Compiler warnings, Clang-Tidy and CodeQL
- Unit, integration, sanitizer and fuzz testing
- Dependency review and automated update proposals
- Security policy and private vulnerability-reporting guidance

## Runtime

- Explicit input/model size limits
- Strong random API keys and digest-only storage
- Constant-time digest comparison
- Per-tenant model namespace and rate limiting
- Bounded request and worker capacity
- Secure response headers
- No inference payload logging

## Container and orchestration

- Non-root UID/GID
- Read-only filesystem and temporary in-memory volume
- All Linux capabilities dropped
- `allowPrivilegeEscalation: false`
- Runtime-default seccomp
- Resource requests and limits
- Readiness/liveness probes
- NetworkPolicy template

## Supply chain

- Container vulnerability scanning
- SPDX SBOM release artifact
- Keyless image signing
- Build provenance attestation
- Dependabot for Actions, Docker and Terraform

## Claims policy

Use “aligned with NCSC secure-development guidance”, “privacy by design” and “controls informed by Cyber Essentials/OWASP”. Do not claim certification, compliance or independent audit without evidence from the relevant organisation and assessment process.
