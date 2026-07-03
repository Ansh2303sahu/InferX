variable "kubeconfig_path" { type = string }
variable "api_key" {
  type      = string
  sensitive = true
  validation {
    condition     = length(var.api_key) >= 32
    error_message = "The API key must be at least 32 characters."
  }
}
