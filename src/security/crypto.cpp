#include "inferx/security/crypto.hpp"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <array>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <vector>

namespace inferx::security {

namespace {

std::string to_hex(std::span<const unsigned char> bytes) {
    std::ostringstream output;
    output << std::hex << std::setfill('0');
    for (unsigned char value : bytes) {
        output << std::setw(2) << static_cast<unsigned int>(value);
    }
    return output.str();
}

} // namespace

Result<std::string> sha256_hex(std::span<const std::byte> input) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_length = 0;
    EVP_MD_CTX *raw_context = EVP_MD_CTX_new();
    if (raw_context == nullptr) {
        return fail(ErrorCode::internal_error, "failed to allocate OpenSSL digest context");
    }
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(raw_context, &EVP_MD_CTX_free);

    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(context.get(), input.data(), input.size()) != 1 ||
        EVP_DigestFinal_ex(context.get(), digest.data(), &digest_length) != 1) {
        return fail(ErrorCode::internal_error, "OpenSSL SHA-256 operation failed");
    }
    return to_hex(std::span<const unsigned char>{digest.data(), digest_length});
}

Result<std::string> sha256_file(const std::string &path, std::size_t max_bytes) {
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return fail(ErrorCode::invalid_argument, "unable to open file for hashing: " + path);

    EVP_MD_CTX *raw_context = EVP_MD_CTX_new();
    if (raw_context == nullptr)
        return fail(ErrorCode::internal_error, "failed to allocate digest context");
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(raw_context, &EVP_MD_CTX_free);
    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1) {
        return fail(ErrorCode::internal_error, "failed to initialise SHA-256");
    }

    std::array<char, 8192> buffer{};
    std::size_t total = 0;
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count <= 0)
            break;
        total += static_cast<std::size_t>(count);
        if (total > max_bytes) {
            return fail(ErrorCode::resource_limit, "file exceeds configured hashing limit");
        }
        if (EVP_DigestUpdate(context.get(), buffer.data(), static_cast<std::size_t>(count)) != 1) {
            return fail(ErrorCode::internal_error, "failed to update SHA-256");
        }
    }

    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digest_length = 0;
    if (EVP_DigestFinal_ex(context.get(), digest.data(), &digest_length) != 1) {
        return fail(ErrorCode::internal_error, "failed to finalise SHA-256");
    }
    return to_hex(std::span<const unsigned char>{digest.data(), digest_length});
}

Result<std::string> random_token(std::size_t bytes) {
    if (bytes < 16 || bytes > 128) {
        return fail(ErrorCode::invalid_argument, "token length must be between 16 and 128 bytes");
    }
    std::vector<unsigned char> token(bytes);
    if (RAND_bytes(token.data(), static_cast<int>(token.size())) != 1) {
        return fail(ErrorCode::internal_error, "cryptographic random generation failed");
    }
    return to_hex(token);
}

bool constant_time_equal(std::string_view lhs, std::string_view rhs) noexcept {
    if (lhs.size() != rhs.size())
        return false;
    return CRYPTO_memcmp(lhs.data(), rhs.data(), lhs.size()) == 0;
}

} // namespace inferx::security
