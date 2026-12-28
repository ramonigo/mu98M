#pragma once
#include "RavenRules.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
namespace RavenLedger {
inline bool ValidSerial(std::uint32_t serial) {return serial!=0 && serial!=0xffffffffu;}
inline std::filesystem::path File(const std::filesystem::path& folder,std::uint32_t serial) {
    return folder/(std::to_string(serial)+".progress");
}
inline RavenRules::PetProgress Load(const std::filesystem::path& folder,std::uint32_t serial) {
    RavenRules::PetProgress result;if(!ValidSerial(serial)) return result;
    std::ifstream file(File(folder,serial));std::string line;
    while(std::getline(file,line)) {
        if(file.eof()) break; // incomplete last write after power loss
        std::istringstream record(line);unsigned version=0;std::uint32_t key=0,xp=0;std::string end;
        if(record>>version>>key>>xp>>end && end=="END" && version==1 && key==serial && xp<=RavenRules::ExperienceForLevel(50))
            result.experience=xp;
    }
    return result;
}
inline bool Save(const std::filesystem::path& folder,std::uint32_t serial,const RavenRules::PetProgress& progress) {
    if(!ValidSerial(serial)) return false;
    std::error_code error;std::filesystem::create_directories(folder,error);if(error) return false;
    std::ofstream file(File(folder,serial),std::ios::app);
    file<<"\n1 "<<serial<<" "<<progress.experience<<" END\n";file.flush();return file.good();
}
}
