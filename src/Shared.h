#ifndef SHARED_H
#define SHARED_H

#include <Windows.h>
#include <filesystem>

#include "Nexus/Nexus.h"
#include "Mumble/Mumble.h"
#include "RTAPI/RTAPI.hpp"
#include "Core/RadialContext.h"

extern HMODULE SelfModule;
extern AddonAPI_t* APIDefs;
extern AddonDefinition_t AddonDef;
extern HWND WindowHandle;

extern Mumble::Data* MumbleLink;
extern Mumble::Identity* MumbleIdentity;
extern NexusLinkData_t* NexusLink;
extern RTAPI::RealTimeData* RTAPIData;

extern CRadialContext* RadialCtx;
extern std::filesystem::path GW2Root;
extern std::filesystem::path AddonDirectory;
extern std::filesystem::path PacksDirectory;
extern std::filesystem::path IconsDirectory;

#endif
