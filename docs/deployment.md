# Deployment

## Local

Use the CMake build or Docker Compose. Set a non-default API key of at least 32 characters.

## Kubernetes

1. Build and publish the image.
2. Replace the image repository in the manifest or Helm values.
3. Create the API-key Secret using a secure secret-management workflow.
4. Apply namespace, deployment, service and NetworkPolicy.
5. Terminate TLS at an ingress and restrict `/metrics` to monitoring systems.
6. Validate health, resource limits and rollback before exposing traffic.

The example Terraform targets an existing cluster; it does not provision a cloud account or managed Kubernetes cluster.
