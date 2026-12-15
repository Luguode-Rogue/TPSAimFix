#include "Runtime.h"
#include "Log.h"
#include <mutex>
#include <cstdlib>

void ReloadSettings()
{
    static std::mutex guard;
    std::lock_guard lock(guard);
    constexpr auto file = "Data\\MCM\\Settings\\TPSAimFix.ini";
    constexpr auto legacy = "Data\\F4SE\\Plugins\\TPSAimFix.ini";
    Options next{};
    bool invalid = false;
    auto number = [&](const char* key, float initial, const char* path, bool slider=false) {
        char value[96]{};
        if (!GetPrivateProfileStringA(std::strcmp(path,file)==0?"Main":"TPSAimFix",key,"",value,sizeof(value),path)) return initial;
        char* end{};
        const float n = std::strtof(value,&end);
        if (*end || !std::isfinite(n) || (slider ? n<1 || n>20 || std::round(n*2)!=n*2 : n!=0 && n!=1)) {
            Log("MCM invalid %s %s=%s; update rejected",path,key,value);
            invalid=true;
        }
        return n;
    };
    auto write = [&](const char* key,const char* value) {
        if (!WritePrivateProfileStringA("Main",key,value,file)) {
            Log("MCM write failed %s error=%lu",key,GetLastError());
            invalid=true;
        }
    };
    if (number("bReset",0,file)==1) {
        write("bApplyCorrection","1"); write("fNearMeters","5.0");
        write("bImpactReticle","1"); write("bReticleAimOnly","0"); write("bReticleAlways","1");
        write("bDisplay","0"); write("bAimOnly","0"); write("bBoth","0");
        write("bImpacts","0"); write("bDetails","0");
        if (!invalid) write("bReset","0");
    } else {
        float on = number("bApplyCorrection",-1,file);
        if (on==-1 && !invalid) {
            on=number("bApplyCorrection",1,legacy);
            if (!invalid && on==0) write("bApplyCorrection","0");
        }
        next.apply=on==1;
        next.reticle=number("bImpactReticle",next.reticle,file)==1;
        next.reticleAimOnly=number("bReticleAimOnly",0,file)==1;
        next.reticleAlways=number("bReticleAlways",next.reticleAlways,file)==1;
        next.display=number("bDisplay",0,file)==1;
        next.aimOnly=number("bAimOnly",0,file)==1;
        next.both=number("bBoth",next.both,file)==1;
        next.impacts=number("bImpacts",next.impacts,file)==1;
        next.details=number("bDetails",0,file)==1;
        float d=number("fNearMeters",5,file,true);
        if (!invalid) next.halfMeters=static_cast<unsigned char>(2*d);
    }
    badSettings=invalid;
    if (invalid) return;
    options.store(next);
    ++epoch;
    Log("MCM reticle=%d aimOnly=%d always=%d",next.reticle,next.reticleAimOnly,next.reticleAlways);
    Log("MCM apply=%d transition=%.1f-%.1fm display=%d aimOnly=%d both=%d impacts=%d details=%d",
        next.apply,0.6f*next.distance(),next.distance(),next.display,next.aimOnly,next.both,next.impacts,next.details);
}

namespace {
HANDLE settingsTimer{};
void CALLBACK checkSettings(void*,BOOLEAN)
{
    // File metadata only. Do not access the movie or engine from the timer.
    static std::mutex timerLock;
    std::lock_guard lock(timerLock);
    static ULONGLONG stamp{};
    static bool failed{};
    WIN32_FILE_ATTRIBUTE_DATA info{};
    ULONGLONG current{};
    if (GetFileAttributesExA("Data\\MCM\\Settings\\TPSAimFix.ini",GetFileExInfoStandard,&info)) {
        current=(ULONGLONG(info.ftLastWriteTime.dwHighDateTime)<<32)|info.ftLastWriteTime.dwLowDateTime;
    } else {
        const DWORD error=GetLastError();
        if (error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND) {
            if (!failed) Log("MCM metadata error=%lu",error);
            failed=true;
            return;
        }
    }
    failed=false;
    if (current!=stamp) {
        stamp=current;
        ReloadSettings();
    }
}
}
void WatchSettings()
{
    if(!CreateTimerQueueTimer(&settingsTimer,nullptr,checkSettings,nullptr,500,500,WT_EXECUTEDEFAULT))
        Log("MCM change tracking registration failed error=%lu",GetLastError());
}
