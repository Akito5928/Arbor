#pragma once
#include "arbor/storage/Database.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <unordered_map>
namespace arbor::services {
struct HistoryEntry { std::int64_t id{}; std::string url,title; std::int64_t visitedAt{}; };
struct Bookmark { std::int64_t id{}; std::string url,title,folder; std::int64_t createdAt{}; };
enum class PermissionDecision { Ask=0, Allow=1, Deny=2 };
enum class DownloadState { InProgress=0, Completed=1, Failed=2, Canceled=3 };
struct DownloadRecord { std::int64_t id{}; std::string url,targetPath,mimeType; DownloadState state{DownloadState::InProgress}; std::int64_t receivedBytes{},totalBytes{-1},startedAt{},completedAt{}; std::uint64_t privateSessionId{}; };
class HistoryService final { public: explicit HistoryService(storage::Database& db):db_(db){} bool Add(std::int64_t profile,std::string url,std::string title,bool privateMode=false); bool Clear(std::int64_t profile); [[nodiscard]] std::vector<HistoryEntry> Recent(std::int64_t profile,std::size_t limit=100); private:storage::Database& db_; };
class BookmarkService final { public: explicit BookmarkService(storage::Database& db):db_(db){} std::optional<std::int64_t> Add(std::int64_t profile,std::string url,std::string title,std::string folder={}); bool Remove(std::int64_t id,std::int64_t profile); [[nodiscard]] std::vector<Bookmark> List(std::int64_t profile); private:storage::Database& db_; };
class DownloadService final { public: explicit DownloadService(storage::Database& db):db_(db){} std::optional<std::int64_t> Start(std::int64_t profile,std::string url,std::string targetPath,std::string mimeType={},bool privateMode=false,std::uint64_t privateSessionId=0); bool Update(std::int64_t id,std::int64_t received,std::int64_t total); bool Finish(std::int64_t id,bool success); bool Cancel(std::int64_t id,std::int64_t profile,bool privateMode=false,std::uint64_t privateSessionId=0); [[nodiscard]] std::vector<DownloadRecord> List(std::int64_t profile,std::size_t limit=100,bool privateMode=false,std::uint64_t privateSessionId=0); void ClearPrivateSession(std::uint64_t sessionId); private:storage::Database& db_; std::int64_t nextPrivateId_{-1}; std::unordered_map<std::int64_t,DownloadRecord> privateDownloads_; };
class PermissionManager final { public: explicit PermissionManager(storage::Database& db):db_(db){} bool Set(std::int64_t profile,std::string origin,std::string permission,PermissionDecision decision,bool privateMode=false,std::uint64_t privateSessionId=0); [[nodiscard]] PermissionDecision Get(std::int64_t profile,std::string_view origin,std::string_view permission,bool privateMode=false,std::uint64_t privateSessionId=0) const; void ClearPrivateSession(std::uint64_t sessionId); private:storage::Database& db_; mutable std::unordered_map<std::string,PermissionDecision> privateDecisions_; };
class SettingsService final { public: explicit SettingsService(storage::Database& db):db_(db){} bool Set(std::int64_t profile,std::string key,std::string value,bool privateMode=false); [[nodiscard]] std::optional<std::string> Get(std::int64_t profile,std::string_view key,bool privateMode=false) const; private:storage::Database& db_; };
}
