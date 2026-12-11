#pragma once
#include "arbor/core/Ids.h"
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
namespace arbor::privacy {
struct PrivateSession { std::uint64_t id{}; ProfileId sourceProfile{}; std::string requestContextKey; std::uint32_t windowCount{}; };
class PrivateSessionManager final {
public:
    [[nodiscard]] std::optional<PrivateSession> Create(ProfileId sourceProfile);
    [[nodiscard]] bool AttachWindow(std::uint64_t sessionId);
    [[nodiscard]] bool DetachWindow(std::uint64_t sessionId);
    [[nodiscard]] const PrivateSession* Find(std::uint64_t sessionId) const;
    [[nodiscard]] std::size_t ActiveCount() const noexcept { return sessions_.size(); }
private: std::uint64_t nextId_{1}; std::unordered_map<std::uint64_t,PrivateSession> sessions_;
};
}
