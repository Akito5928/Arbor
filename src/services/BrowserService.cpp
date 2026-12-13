#include "arbor/services/BrowserService.h"
#include <algorithm>
namespace arbor::services {
bool IsAllowedNavigationUrl(std::string_view url){if(url.empty()||url.size()>8192)return false;for(unsigned char c:url)if(c<0x20||c==0x7f)return false;if(url=="about:blank"||url=="arbor-ui://app"||url.starts_with("arbor-ui://app/"))return true;return url.starts_with("https://")||url.starts_with("http://");}
BrowserService::BrowserService(storage::Database& db):db_(db){}
bool BrowserService::Initialize(){
    auto q=db_.Prepare("SELECT id,name,storage_path FROM profiles ORDER BY id");
    if(!q.Step()) return false;
    while(q.IsRow()){Profile p{static_cast<ProfileId>(q.Int64(0)),q.Text(1),q.Text(2)};profiles_.emplace(p.id,p);nextProfile_.store(std::max(nextProfile_.load(),p.id+1));if(!q.Step())break;}
    if(profiles_.empty()) return CreateProfile("Default").has_value();
    auto wq=db_.Prepare("SELECT id,profile_id,active_tab_id FROM windows WHERE mode=0 ORDER BY id");
    if(!wq.Step()) return false;
    while(wq.IsRow()){
        BrowserWindowState w;w.id=static_cast<WindowId>(wq.Int64(0));w.profileId=static_cast<ProfileId>(wq.Int64(1));w.activeTabId=static_cast<TabId>(wq.Int64(2));
        if(profiles_.contains(w.profileId)){windows_.AddWindow(w);nextWindow_.store(std::max(nextWindow_.load(),w.id+1));}
        if(!wq.Step())break;
    }
    auto tq=db_.Prepare("SELECT id,window_id,profile_id,url,title,position,is_pinned,is_muted FROM tabs ORDER BY window_id,position");
    if(!tq.Step()) return false;
    while(tq.IsRow()){
        TabState t;t.id=static_cast<TabId>(tq.Int64(0));t.windowId=static_cast<WindowId>(tq.Int64(1));t.profileId=static_cast<ProfileId>(tq.Int64(2));t.url=tq.Text(3);t.title=tq.Text(4);t.isPinned=tq.Int64(6)!=0;t.isMuted=tq.Int64(7)!=0;t.browserId=nextBrowser_.fetch_add(1);
        auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(t.windowId));if(w&&w->profileId==t.profileId){tabs_.emplace(t.id,t);navigation_[t.id].entries.push_back(t.url);w->tabOrder.push_back(t.id);nextTab_.store(std::max(nextTab_.load(),t.id+1));}
        if(!tq.Step())break;
    }
    for(const auto& wcopy:windows_.All()){auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(wcopy.first));if(w&&!w->tabOrder.empty()&&std::find(w->tabOrder.begin(),w->tabOrder.end(),w->activeTabId)==w->tabOrder.end()){w->activeTabId=w->tabOrder.front();auto a=db_.Prepare("UPDATE windows SET active_tab_id=? WHERE id=?");a.Bind(1,storage::SqlValue{static_cast<std::int64_t>(w->activeTabId)});a.Bind(2,storage::SqlValue{static_cast<std::int64_t>(w->id)});a.Step();}}
    return true;
}
std::optional<Profile> BrowserService::CreateProfile(std::string name){if(name.empty())return{};const auto id=nextProfile_.fetch_add(1);const auto path="data/profiles/"+std::to_string(id);auto s=db_.Prepare("INSERT INTO profiles(id,name,storage_path) VALUES(?,?,?)");if(!s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(id)})||!s.Bind(2,name)||!s.Bind(3,path)||!s.Step())return{};Profile p{id,std::move(name),path};profiles_.emplace(id,p);return p;}
std::optional<BrowserWindowState> BrowserService::CreateWindow(ProfileId profileId,BrowsingMode mode,std::uint64_t privateSessionId){if(!profiles_.contains(profileId))return{};BrowserWindowState w;w.id=nextWindow_.fetch_add(1);w.profileId=profileId;w.mode=mode;if(mode==BrowsingMode::Private){if(privateSessionId==0){auto session=privateSessions_.Create(profileId);if(!session)return{};privateSessionId=session->id;}if(!privateSessions_.AttachWindow(privateSessionId))return{};const auto* session=privateSessions_.Find(privateSessionId);if(!session||session->sourceProfile!=profileId){(void)privateSessions_.DetachWindow(privateSessionId);return{};}w.privateSessionId=privateSessionId;}if(mode==BrowsingMode::Normal){auto s=db_.Prepare("INSERT INTO windows(id,profile_id,mode,active_tab_id) VALUES(?,?,0,0)");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(w.id)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(profileId)});if(!s.Step())return{};}if(!windows_.AddWindow(w)){if(w.mode==BrowsingMode::Private)(void)privateSessions_.DetachWindow(w.privateSessionId);return{};}return w;}
std::optional<TabState> BrowserService::CreateTab(WindowId windowId,std::string url){auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(windowId));if(!w)return{};if(url.empty())url="about:blank";if(!IsAllowedNavigationUrl(url))return{};TabState t;t.id=nextTab_.fetch_add(1);t.windowId=windowId;t.profileId=w->profileId;t.browserId=nextBrowser_.fetch_add(1);t.url=std::move(url);t.title=t.url;if(w->mode==BrowsingMode::Normal){auto s=db_.Prepare("INSERT INTO tabs(id,window_id,profile_id,url,title,position) VALUES(?,?,?,?,?,?)");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(t.id)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(windowId)});s.Bind(3,storage::SqlValue{static_cast<std::int64_t>(t.profileId)});s.Bind(4,t.url);s.Bind(5,t.title);s.Bind(6,storage::SqlValue{static_cast<std::int64_t>(w->tabOrder.size())});if(!s.Step())return{};}tabs_.emplace(t.id,t);navigation_[t.id].entries.push_back(t.url);w->tabOrder.push_back(t.id);w->activeTabId=t.id;if(w->mode==BrowsingMode::Normal){auto a=db_.Prepare("UPDATE windows SET active_tab_id=? WHERE id=?");a.Bind(1,storage::SqlValue{static_cast<std::int64_t>(t.id)});a.Bind(2,storage::SqlValue{static_cast<std::int64_t>(windowId)});a.Step();}return t;}
bool BrowserService::CloseTab(TabId id){auto it=tabs_.find(id);if(it==tabs_.end())return false;auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(it->second.windowId));if(w){w->tabOrder.erase(std::remove(w->tabOrder.begin(),w->tabOrder.end(),id),w->tabOrder.end());if(w->activeTabId==id)w->activeTabId=w->tabOrder.empty()?0:w->tabOrder.back();if(w->mode==BrowsingMode::Normal){auto a=db_.Prepare("UPDATE windows SET active_tab_id=? WHERE id=?");a.Bind(1,storage::SqlValue{static_cast<std::int64_t>(w->activeTabId)});a.Bind(2,storage::SqlValue{static_cast<std::int64_t>(w->id)});a.Step();auto position=db_.Prepare("SELECT position FROM tabs WHERE id=?");position.Bind(1,storage::SqlValue{static_cast<std::int64_t>(id)});std::int64_t oldPosition=-1;if(position.Step()&&position.IsRow())oldPosition=position.Int64(0);auto s=db_.Prepare("DELETE FROM tabs WHERE id=?");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(id)});s.Step();if(oldPosition>=0){auto order=db_.Prepare("UPDATE tabs SET position=position-1 WHERE window_id=? AND position>?");order.Bind(1,storage::SqlValue{static_cast<std::int64_t>(w->id)});order.Bind(2,storage::SqlValue{oldPosition});order.Step();}}}navigation_.erase(id);tabs_.erase(it);return true;}
bool BrowserService::CloseWindow(WindowId id){auto* w=windows_.FindWindow(id);if(!w)return false;auto ids=w->tabOrder;const auto mode=w->mode;const auto sessionId=w->privateSessionId;for(auto t:ids)CloseTab(t);if(mode==BrowsingMode::Normal){auto s=db_.Prepare("DELETE FROM windows WHERE id=?");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(id)});s.Step();}const bool removed=windows_.RemoveWindow(id);if(removed&&mode==BrowsingMode::Private){const auto* session=privateSessions_.Find(sessionId);const bool last=session&&session->windowCount==1;const bool detached=privateSessions_.DetachWindow(sessionId);if(last&&detached&&privateSessionClosed_)privateSessionClosed_(sessionId);}return removed;}
bool BrowserService::Navigate(TabId id,std::string url){auto it=tabs_.find(id);if(it==tabs_.end()||!IsAllowedNavigationUrl(url))return false;auto& h=navigation_[id];if(!h.entries.empty()&&h.index+1<h.entries.size())h.entries.erase(h.entries.begin()+static_cast<std::ptrdiff_t>(h.index+1),h.entries.end());h.entries.push_back(url);h.index=h.entries.size()-1;it->second.url=std::move(url);it->second.title=it->second.url;it->second.loadState=TabLoadState::Loading;auto* w=windows_.FindWindow(it->second.windowId);if(w&&w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE tabs SET url=?,title=? WHERE id=?");s.Bind(1,it->second.url);s.Bind(2,it->second.title);s.Bind(3,storage::SqlValue{static_cast<std::int64_t>(id)});s.Step();}return true;}
bool BrowserService::ApplyContentEvent(const rendering::ContentBrowserEvent& event){
    if(!event.IsValid())return false;
    auto it=tabs_.find(event.binding.tabId);
    if(it==tabs_.end()||it->second.browserId!=event.binding.browserId)return false;
    auto* window=windows_.FindWindow(it->second.windowId);
    if(!window||window->activeTabId!=event.binding.tabId)return false;
    auto& tab=it->second;
    switch(event.kind){
    case rendering::ContentEventKind::AddressChanged:{
        if(!IsAllowedNavigationUrl(event.value)||event.value=="arbor-ui://app"||event.value.starts_with("arbor-ui://app/"))return false;
        tab.url=event.value;
        auto& history=navigation_[tab.id];
        if(history.entries.empty()){history.entries.push_back(tab.url);history.index=0;}
        else if(history.index<history.entries.size())history.entries[history.index]=tab.url;
        else {history.entries.push_back(tab.url);history.index=history.entries.size()-1;}
        break;
    }
    case rendering::ContentEventKind::TitleChanged:
        tab.title=event.value.empty()?tab.url:event.value;
        break;
    case rendering::ContentEventKind::LoadingStarted:
        tab.loadState=TabLoadState::Loading;
        break;
    case rendering::ContentEventKind::LoadingEnded:
        tab.loadState=TabLoadState::Loaded;
        break;
    case rendering::ContentEventKind::LoadFailed:
        tab.loadState=TabLoadState::Failed;
        break;
    }
    if(window->mode==BrowsingMode::Normal){
        auto update=db_.Prepare("UPDATE tabs SET url=?,title=? WHERE id=?");
        if(!update.Bind(1,tab.url)||!update.Bind(2,tab.title)||!update.Bind(3,storage::SqlValue{static_cast<std::int64_t>(tab.id)})||!update.Step())return false;
    }
    return true;
}
bool BrowserService::GoBack(TabId id){auto i=tabs_.find(id);auto h=navigation_.find(id);if(i==tabs_.end()||h==navigation_.end()||h->second.index==0)return false;--h->second.index;i->second.url=h->second.entries[h->second.index];i->second.loadState=TabLoadState::Loading;auto* w=windows_.FindWindow(i->second.windowId);if(w&&w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE tabs SET url=? WHERE id=?");s.Bind(1,i->second.url);s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(id)});s.Step();}return true;}
bool BrowserService::GoForward(TabId id){auto i=tabs_.find(id);auto h=navigation_.find(id);if(i==tabs_.end()||h==navigation_.end()||h->second.index+1>=h->second.entries.size())return false;++h->second.index;i->second.url=h->second.entries[h->second.index];i->second.loadState=TabLoadState::Loading;auto* w=windows_.FindWindow(i->second.windowId);if(w&&w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE tabs SET url=? WHERE id=?");s.Bind(1,i->second.url);s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(id)});s.Step();}return true;}
bool BrowserService::Reload(TabId id){auto i=tabs_.find(id);if(i==tabs_.end())return false;i->second.loadState=TabLoadState::Loading;return true;}
bool BrowserService::SetActiveTab(WindowId wid,TabId tid){auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(wid));if(!w||std::find(w->tabOrder.begin(),w->tabOrder.end(),tid)==w->tabOrder.end())return false;w->activeTabId=tid;if(w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE windows SET active_tab_id=? WHERE id=?");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(tid)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(wid)});return s.Step();}return true;}
bool BrowserService::MoveTab(TabId id,std::size_t index){auto it=tabs_.find(id);if(it==tabs_.end())return false;auto* w=const_cast<BrowserWindowState*>(windows_.FindWindow(it->second.windowId));if(!w)return false;auto old=std::find(w->tabOrder.begin(),w->tabOrder.end(),id);if(old==w->tabOrder.end())return false;w->tabOrder.erase(old);index=std::min(index,w->tabOrder.size());w->tabOrder.insert(w->tabOrder.begin()+static_cast<std::ptrdiff_t>(index),id);if(w->mode==BrowsingMode::Normal){if(!db_.Begin())return false;auto s=db_.Prepare("UPDATE tabs SET position=? WHERE id=?");for(std::size_t n=0;n<w->tabOrder.size();++n){s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(n)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(w->tabOrder[n])});if(!s.Step()){db_.Rollback();return false;}s.Reset();}if(!db_.Commit()){db_.Rollback();return false;}}return true;}
bool BrowserService::SetTabPinned(TabId id,bool v){auto i=tabs_.find(id);if(i==tabs_.end())return false;i->second.isPinned=v;auto* w=windows_.FindWindow(i->second.windowId);if(w&&w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE tabs SET is_pinned=? WHERE id=?");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(v)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(id)});return s.Step();}return true;}bool BrowserService::SetTabMuted(TabId id,bool v){auto i=tabs_.find(id);if(i==tabs_.end())return false;i->second.isMuted=v;auto* w=windows_.FindWindow(i->second.windowId);if(w&&w->mode==BrowsingMode::Normal){auto s=db_.Prepare("UPDATE tabs SET is_muted=? WHERE id=?");s.Bind(1,storage::SqlValue{static_cast<std::int64_t>(v)});s.Bind(2,storage::SqlValue{static_cast<std::int64_t>(id)});return s.Step();}return true;}
const TabState* BrowserService::FindTab(TabId id)const{auto i=tabs_.find(id);return i==tabs_.end()?nullptr:&i->second;}const BrowserWindowState* BrowserService::FindWindow(WindowId id)const{return windows_.FindWindow(id);}std::vector<TabState> BrowserService::TabsForWindow(WindowId id)const{std::vector<TabState> out;auto* w=windows_.FindWindow(id);if(!w)return out;for(auto tid:w->tabOrder)if(auto* t=FindTab(tid))out.push_back(*t);return out;}std::vector<BrowserWindowState> BrowserService::Windows()const{std::vector<BrowserWindowState> out;for(auto& [id,w]:windows_.All())out.push_back(w);std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.id<b.id;});return out;}std::vector<Profile> BrowserService::Profiles()const{std::vector<Profile> out;for(auto& [id,p]:profiles_)out.push_back(p);std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.id<b.id;});return out;}
std::optional<std::string> BrowserService::PrivateRequestContextKey(WindowId id)const{auto* w=windows_.FindWindow(id);if(!w||w->mode!=BrowsingMode::Private)return{};auto* s=privateSessions_.Find(w->privateSessionId);if(!s)return{};return s->requestContextKey;}
}
