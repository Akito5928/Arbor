#include "arbor/privacy/PrivateSessionManager.h"
namespace arbor::privacy {
std::optional<PrivateSession> PrivateSessionManager::Create(ProfileId profile){if(!profile)return{};PrivateSession s;s.id=nextId_++;s.sourceProfile=profile;s.requestContextKey="arbor-private-session-"+std::to_string(s.id);sessions_.emplace(s.id,s);return s;}
bool PrivateSessionManager::AttachWindow(std::uint64_t id){auto i=sessions_.find(id);if(i==sessions_.end())return false;++i->second.windowCount;return true;}
bool PrivateSessionManager::DetachWindow(std::uint64_t id){auto i=sessions_.find(id);if(i==sessions_.end()||i->second.windowCount==0)return false;if(--i->second.windowCount==0)sessions_.erase(i);return true;}
const PrivateSession* PrivateSessionManager::Find(std::uint64_t id)const{auto i=sessions_.find(id);return i==sessions_.end()?nullptr:&i->second;}
}
