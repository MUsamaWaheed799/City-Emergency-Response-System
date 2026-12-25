#pragma once
#include "services/EmergencySystem.h"
#include <string>

bool saveState(const EmergencySystem& s, const std::string& file);
// false if there is no saved file; throws if the file is corrupt
bool loadState(EmergencySystem& s, const std::string& file);
