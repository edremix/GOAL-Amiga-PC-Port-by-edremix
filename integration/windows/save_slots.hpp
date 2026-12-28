#pragma once
#include <filesystem>
#include <string>
#include <stdexcept>
inline std::wstring save_slot_name(bool modern,unsigned slot){
 if(slot>=5)throw std::out_of_range("Speicherplatz muss zwischen 1 und 5 liegen.");
 return std::wstring(modern?L"Spielstand-2026":L"Spielstand")+(slot?L"-"+std::to_wstring(slot+1):L"")+L".goal";
}
inline std::filesystem::path backup_save_path(std::filesystem::path path){path+=L".bak";return path;}
