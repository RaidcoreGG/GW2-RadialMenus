#include "Shared.h"

HMODULE SelfModule                   = nullptr;
AddonAPI_t* APIDefs                    = nullptr;
AddonDefinition_t AddonDef             = {};
HWND WindowHandle                    = nullptr;

Mumble::Data* MumbleLink             = nullptr;
Mumble::Identity* MumbleIdentity     = nullptr;
NexusLinkData_t* NexusLink             = nullptr;
RTAPI::RealTimeData* RTAPIData       = nullptr;

CRadialContext* RadialCtx            = nullptr;
std::filesystem::path GW2Root        = {};
std::filesystem::path AddonDirectory = {};
std::filesystem::path PacksDirectory = {};
std::filesystem::path IconsDirectory = {};
