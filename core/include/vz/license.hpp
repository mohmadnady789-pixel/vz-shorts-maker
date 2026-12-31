#pragma once
#include <string>
#include <vector>
namespace vz {
struct LicenseClaims {
    std::string license_id;
    std::string hwid_hash;
    std::string plan;
    std::string issued_at;
    std::string expires_at;
    std::vector<std::string> features;
    std::string signature_base64;
};
struct LicenseCheck { bool valid = false; std::string reason; };
// M3 implementation: Ed25519 public-key verification and local HWID comparison.
// No private signing key is ever stored in a client build.
LicenseCheck verifyOfflineLicense(const LicenseClaims &claims, const std::string &expected_hwid_hash);
} // namespace vz
