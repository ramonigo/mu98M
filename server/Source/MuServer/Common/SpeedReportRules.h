#pragma once
#include <cstdint>
namespace SpeedReportRules {
constexpr std::uint32_t WindowMs=2000;
struct Entry {int physical=-1,magic=-1;std::uint32_t changedAt=0;};
struct History {
    Entry previous[16]{};unsigned cursor=0;
    void Record(int physical,int magic,std::uint32_t now) {
        if(physical<0 || magic<0) return;
        for(auto& entry:previous) if(entry.physical==physical && entry.magic==magic) {entry.changedAt=now;return;}
        previous[cursor]={physical,magic,now};cursor=(cursor+1)%16;
    }
    bool Matches(int physical,int magic,std::uint32_t now) const {
        if(physical<0 || magic<0) return false;
        for(const auto& entry:previous)
            if(entry.physical==physical && entry.magic==magic && std::uint32_t(now-entry.changedAt)<=WindowMs) return true;
        return false;
    }
};
}
