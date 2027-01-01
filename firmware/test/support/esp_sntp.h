// EnvNode native SNTP double: see repository LICENSE.
#pragma once
#include <string>
#include <vector>
enum sntp_sync_status_t { SNTP_SYNC_STATUS_RESET, SNTP_SYNC_STATUS_COMPLETED, SNTP_SYNC_STATUS_IN_PROGRESS };
struct NativeSntpState {
    sntp_sync_status_t status = SNTP_SYNC_STATUS_RESET;
    bool enabled=false;
    int stops=0,starts=0,mode=-1;
    std::string servers[3];
    std::vector<std::string> events;
};
inline NativeSntpState& nativeSntp() {static NativeSntpState state;return state;}
constexpr int ESP_SNTP_OPMODE_POLL=0;
inline void esp_sntp_set_sync_status(sntp_sync_status_t status) { nativeSntp().status = status; }
inline sntp_sync_status_t esp_sntp_get_sync_status() {
    const auto status = nativeSntp().status;
    if (status == SNTP_SYNC_STATUS_COMPLETED) nativeSntp().status = SNTP_SYNC_STATUS_RESET;
    return status;
}
inline bool esp_sntp_enabled(){return nativeSntp().enabled;}
inline void esp_sntp_stop(){auto& s=nativeSntp();++s.stops;s.enabled=false;s.events.push_back("stop");}
inline void esp_sntp_setoperatingmode(int mode){nativeSntp().mode=mode;nativeSntp().events.push_back("mode");}
inline void esp_sntp_setservername(int index,const char* name){nativeSntp().servers[index]=name?name:"";nativeSntp().events.push_back("server");}
inline void esp_sntp_init(){auto& s=nativeSntp();++s.starts;s.enabled=true;s.events.push_back("start");}
