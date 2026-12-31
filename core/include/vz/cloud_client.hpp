#pragma once
#include <string>
namespace vz {
// M3/M5 optional network adapter. The application must remain usable if absent.
// Implement only signed update downloads and explicitly consented JSON uploads.
class CloudClient {
public:
    virtual ~CloudClient() = default;
    virtual bool checkForUpdates(std::string *manifest_json, std::string *error) = 0;
    virtual bool uploadConsentJson(const std::string &json_path, std::string *error) = 0;
};
} // namespace vz
