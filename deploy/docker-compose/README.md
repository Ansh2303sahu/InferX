# Docker Compose deployment

From the repository root:

```bash
export INFERX_API_KEY='replace-with-at-least-32-random-characters'
docker compose up --build
curl http://localhost:8080/health
curl -X POST http://localhost:8080/v1/predict \
  -H 'X-Tenant-ID: demo-tenant' \
  -H "X-API-Key: ${INFERX_API_KEY}" \
  --data '1 2 -1'
```

TLS is expected to terminate at a trusted reverse proxy or ingress. Do not expose the plain HTTP demo endpoint directly to the public internet.
