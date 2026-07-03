# Privacy design

InferX is designed to process tensors without retaining request content.

- Raw inputs and outputs are not written to audit logs.
- Metrics contain aggregate counts and latency only.
- Request IDs are random and do not encode user identity.
- Tenant IDs should be internal pseudonymous identifiers.
- Transport payload retention is zero in the current implementation.
- Operators should not add payload logging during debugging.

A real SaaS deployment must add a data inventory, retention policy, lawful-basis assessment, deletion workflow, processor agreements and a DPIA where appropriate. This repository alone does not establish UK GDPR compliance.
