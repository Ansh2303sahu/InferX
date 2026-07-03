#include "inferx/concurrency/thread_pool.hpp"
#include "inferx/model/model_loader.hpp"
#include "inferx/model/model_registry.hpp"
#include "inferx/observability/audit_logger.hpp"
#include "inferx/observability/metrics.hpp"
#include "inferx/security/api_key_store.hpp"
#include "inferx/security/crypto.hpp"
#include "inferx/security/rate_limiter.hpp"
#include "inferx/service/inference_service.hpp"

#include <arpa/inet.h>
#include <charconv>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

namespace {

constexpr std::size_t kMaxRequestBytes = 64U * 1024U;
volatile std::sig_atomic_t stop_requested = 0;

void handle_signal(int) {
    stop_requested = 1;
}

std::string lower(std::string value) {
    for (char &character : value) {
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    }
    return value;
}

struct HttpRequest {
    std::string method;
    std::string target;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};

inferx::Result<HttpRequest> read_request(int socket_fd) {
    std::string buffer;
    buffer.reserve(4096);
    std::array<char, 4096> chunk{};
    std::size_t header_end = std::string::npos;
    std::size_t expected_size = 0;

    while (buffer.size() < kMaxRequestBytes) {
        const auto count = ::recv(socket_fd, chunk.data(), chunk.size(), 0);
        if (count <= 0)
            break;
        buffer.append(chunk.data(), static_cast<std::size_t>(count));
        if (header_end == std::string::npos) {
            header_end = buffer.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                expected_size = header_end + 4;
                const auto content_length_position =
                    lower(buffer.substr(0, header_end)).find("content-length:");
                if (content_length_position != std::string::npos) {
                    const auto value_start = content_length_position + std::strlen("content-length:");
                    const auto value_end = buffer.find("\r\n", value_start);
                    std::string_view length_text{buffer.data() + value_start, value_end - value_start};
                    const auto first_digit = length_text.find_first_not_of(" \t");
                    if (first_digit == std::string_view::npos) {
                        return inferx::fail(inferx::ErrorCode::parse_error, "invalid Content-Length");
                    }
                    length_text.remove_prefix(first_digit);
                    std::size_t content_length = 0;
                    const auto [parsed_to, parse_error] = std::from_chars(
                        length_text.data(), length_text.data() + length_text.size(), content_length);
                    if (parse_error != std::errc{} || parsed_to != length_text.data() + length_text.size() ||
                        content_length > kMaxRequestBytes - expected_size) {
                        return inferx::fail(inferx::ErrorCode::resource_limit,
                                            "invalid or excessive Content-Length");
                    }
                    expected_size += content_length;
                }
            }
        }
        if (header_end != std::string::npos && buffer.size() >= expected_size)
            break;
    }
    if (buffer.size() >= kMaxRequestBytes) {
        return inferx::fail(inferx::ErrorCode::resource_limit, "HTTP request exceeds 64 KiB limit");
    }
    if (header_end == std::string::npos) {
        return inferx::fail(inferx::ErrorCode::parse_error, "incomplete HTTP headers");
    }

    HttpRequest request;
    std::istringstream headers_stream(buffer.substr(0, header_end));
    std::string request_line;
    std::getline(headers_stream, request_line);
    if (!request_line.empty() && request_line.back() == '\r')
        request_line.pop_back();
    std::istringstream request_line_stream(request_line);
    std::string protocol;
    if (!(request_line_stream >> request.method >> request.target >> protocol) ||
        protocol.rfind("HTTP/", 0) != 0) {
        return inferx::fail(inferx::ErrorCode::parse_error, "invalid HTTP request line");
    }

    for (std::string line; std::getline(headers_stream, line);) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const auto separator = line.find(':');
        if (separator == std::string::npos)
            continue;
        std::string name = lower(line.substr(0, separator));
        std::string value = line.substr(separator + 1);
        const auto first = value.find_first_not_of(" \t");
        value = first == std::string::npos ? std::string{} : value.substr(first);
        request.headers.emplace(std::move(name), std::move(value));
    }
    request.body = buffer.substr(header_end + 4);
    return request;
}

void send_response(int socket_fd, int status, std::string_view status_text, std::string_view content_type,
                   const std::string &body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << status << ' ' << status_text << "\r\n"
             << "Content-Type: " << content_type << "\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Connection: close\r\n"
             << "X-Content-Type-Options: nosniff\r\n"
             << "Cache-Control: no-store\r\n\r\n"
             << body;
    const std::string payload = response.str();
    std::size_t sent = 0;
    while (sent < payload.size()) {
        const auto count = ::send(socket_fd, payload.data() + sent, payload.size() - sent, MSG_NOSIGNAL);
        if (count <= 0)
            break;
        sent += static_cast<std::size_t>(count);
    }
}

std::string json_error(std::string_view message) {
    std::string safe;
    safe.reserve(message.size());
    for (char c : message) {
        if (c == '"' || c == '\\')
            safe += '\\';
        if (static_cast<unsigned char>(c) >= 0x20U)
            safe += c;
    }
    return "{\"error\":\"" + safe + "\"}\n";
}

inferx::Result<inferx::Tensor> parse_vector(std::string_view body) {
    std::istringstream input{std::string(body)};
    std::vector<float> values;
    for (float value = 0.0F; input >> value;) {
        values.push_back(value);
        if (values.size() > 4096) {
            return inferx::fail(inferx::ErrorCode::resource_limit, "input vector exceeds 4096 values");
        }
    }
    if (!input.eof() || values.empty()) {
        return inferx::fail(inferx::ErrorCode::parse_error,
                            "body must contain whitespace-separated float values");
    }
    auto shape = inferx::Shape::create({1, values.size()});
    if (!shape)
        return std::unexpected(shape.error());
    return inferx::Tensor::from_values<float>(*shape, values);
}

void handle_client(int client_fd, inferx::InferenceService &service, inferx::observability::Metrics &metrics,
                   const std::string &model_name) {
    struct SocketCloser {
        int fd;
        ~SocketCloser() {
            if (fd >= 0)
                ::close(fd);
        }
    } closer{client_fd};
    auto request = read_request(client_fd);
    if (!request) {
        send_response(client_fd, 400, "Bad Request", "application/json", json_error(request.error().message));
        return;
    }
    if (request->method == "GET" && request->target == "/health") {
        send_response(client_fd, 200, "OK", "application/json", "{\"status\":\"healthy\"}\n");
        return;
    }
    if (request->method == "GET" && request->target == "/metrics") {
        send_response(client_fd, 200, "OK", "text/plain; version=0.0.4", metrics.render_prometheus());
        return;
    }
    if (request->method != "POST" || request->target != "/v1/predict") {
        send_response(client_fd, 404, "Not Found", "application/json", json_error("route not found"));
        return;
    }

    const auto tenant = request->headers.find("x-tenant-id");
    const auto api_key = request->headers.find("x-api-key");
    if (tenant == request->headers.end() || api_key == request->headers.end()) {
        send_response(client_fd, 401, "Unauthorized", "application/json",
                      json_error("X-Tenant-ID and X-API-Key are required"));
        return;
    }
    auto tensor = parse_vector(request->body);
    if (!tensor) {
        send_response(client_fd, 400, "Bad Request", "application/json", json_error(tensor.error().message));
        return;
    }
    auto request_id = inferx::security::random_token(16);
    if (!request_id) {
        send_response(client_fd, 500, "Internal Server Error", "application/json",
                      json_error("request ID generation failed"));
        return;
    }

    inferx::InferenceRequest inference{.request_id = *request_id,
                                       .tenant_id = tenant->second,
                                       .api_key = api_key->second,
                                       .model_name = model_name,
                                       .inputs = {{"x", std::move(*tensor)}}};
    auto response = service.predict(std::move(inference));
    if (!response) {
        int status = 422;
        std::string_view status_text = "Unprocessable Entity";
        if (response.error().code == inferx::ErrorCode::authentication_failed) {
            status = 401;
            status_text = "Unauthorized";
        }
        if (response.error().code == inferx::ErrorCode::rate_limited) {
            status = 429;
            status_text = "Too Many Requests";
        }
        if (response.error().code == inferx::ErrorCode::model_not_found) {
            status = 404;
            status_text = "Not Found";
        }
        send_response(client_fd, status, status_text, "application/json",
                      json_error(response.error().message));
        return;
    }

    const auto &output_tensor = response->outputs.begin()->second;
    auto values = output_tensor.data<float>();
    if (!values) {
        send_response(client_fd, 500, "Internal Server Error", "application/json",
                      json_error("output conversion failed"));
        return;
    }
    std::ostringstream body;
    body << "{\"request_id\":\"" << response->request_id << "\",\"model_version\":\""
         << response->model_version << "\",\"latency_ns\":" << response->latency.count() << ",\"outputs\":[";
    for (std::size_t i = 0; i < values->size(); ++i) {
        if (i != 0)
            body << ',';
        body << (*values)[i];
    }
    body << "]}\n";
    send_response(client_fd, 200, "OK", "application/json", body.str());
}

} // namespace

int main(int argc, char **argv) {
    std::string model_path = "models/demo.ifx";
    int port = 8080;
    if (argc > 1)
        model_path = argv[1];
    if (argc > 2)
        port = std::stoi(argv[2]);
    if (port < 1 || port > 65535) {
        std::cerr << "Port must be between 1 and 65535\n";
        return 2;
    }

    inferx::ModelLoader loader;
    auto model = loader.load(model_path);
    if (!model) {
        std::cerr << "Model load failed: " << model.error().message << '\n';
        return 1;
    }

    inferx::ModelRegistry registry;
    inferx::security::ApiKeyStore keys;
    inferx::security::RateLimiter limiter(100.0, 20.0);
    inferx::observability::Metrics metrics;
    inferx::observability::AuditLogger audit(std::clog);
    const std::string tenant =
        std::getenv("INFERX_TENANT_ID") ? std::getenv("INFERX_TENANT_ID") : "demo-tenant";
    std::string api_key;
    if (const char *configured = std::getenv("INFERX_API_KEY")) {
        api_key = configured;
        auto imported = keys.import_key(tenant, "environment", api_key);
        if (!imported) {
            std::cerr << "Configured API key is invalid: " << imported.error().message << '\n';
            return 1;
        }
    } else {
        auto issued = keys.issue(tenant, "development-only");
        if (!issued)
            return 1;
        api_key = issued->plaintext_key;
        std::clog << "Development API key (set INFERX_API_KEY in deployments): " << api_key << '\n';
    }
    if (auto status = registry.register_model(tenant, *model); !status) {
        std::cerr << status.error().message << '\n';
        return 1;
    }
    inferx::InferenceService service(registry, keys, limiter, metrics, audit);
    inferx::concurrency::ThreadPool workers(std::max(2U, std::thread::hardware_concurrency()), 256);

    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "socket() failed\n";
        return 1;
    }
    int reuse = 1;
    ::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    if (::bind(server_fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
        ::listen(server_fd, 128) != 0) {
        std::cerr << "Failed to bind/listen on port " << port << ": " << std::strerror(errno) << '\n';
        ::close(server_fd);
        return 1;
    }

    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);
    std::cout << "InferX listening on 0.0.0.0:" << port << " model=" << (*model)->name << " tenant=" << tenant
              << '\n';
    std::cout.flush();

    while (!stop_requested) {
        sockaddr_in client_address{};
        socklen_t client_length = sizeof(client_address);
        const int client_fd =
            ::accept(server_fd, reinterpret_cast<sockaddr *>(&client_address), &client_length);
        if (client_fd < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        timeval timeout{5, 0};
        ::setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        ::setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        try {
            workers.submit([client_fd, &service, &metrics, model_name = (*model)->name] {
                handle_client(client_fd, service, metrics, model_name);
            });
        } catch (...) {
            ::close(client_fd);
        }
    }
    ::close(server_fd);
    workers.shutdown();
    return 0;
}
