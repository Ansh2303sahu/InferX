provider "kubernetes" {
  config_path = var.kubeconfig_path
}

provider "helm" {
  kubernetes {
    config_path = var.kubeconfig_path
  }
}

resource "kubernetes_namespace_v1" "inferx" {
  metadata {
    name = "inferx"
    labels = {
      "pod-security.kubernetes.io/enforce" = "restricted"
    }
  }
}

resource "kubernetes_secret_v1" "inferx" {
  metadata {
    name      = "inferx-secrets"
    namespace = kubernetes_namespace_v1.inferx.metadata[0].name
  }
  data = { "api-key" = var.api_key }
  type = "Opaque"
}

resource "helm_release" "inferx" {
  name       = "inferx"
  namespace  = kubernetes_namespace_v1.inferx.metadata[0].name
  chart      = "../helm/inferx"
  depends_on = [kubernetes_secret_v1.inferx]
}
