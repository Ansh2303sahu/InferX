# Operational runbook

## Health failure

1. Check pod/process status and recent exit code.
2. Query `/health` locally inside the network boundary.
3. Inspect structured audit/error logs without exposing credentials.
4. Verify the model file exists and its SHA-256 matches the approved artifact.
5. Roll back the image/model version if the failure began after a deployment.

## High error rate

1. Compare authentication, rate-limit, model-not-found and execution failures.
2. Confirm request shape matches the active model.
3. Check memory/CPU limits and queue saturation.
4. Reduce traffic or replicas only after identifying the bottleneck.

## Suspected key compromise

1. Revoke/replace the API key.
2. Search audit events by tenant and request ID.
3. Preserve relevant logs under incident procedures.
4. Review deployment secret access and CI logs.

## Rollback

Deploy the previously signed image digest and previously approved model digest. Do not roll back by mutable tag alone.
