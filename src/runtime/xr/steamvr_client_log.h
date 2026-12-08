// What SteamVR's OpenXR client says about a refused instance.
//
// On Windows SteamVR fails xrCreateInstance with XR_ERROR_RUNTIME_FAILURE while
// no headset is connected to it (a Steam Frame or Quest not streaming yet:
// "Received connect response VRInitError_Driver_WirelessHmdNotConnected", or
// with SteamVR closed "Returning HmdNotFound because the client-side presence
// check failed"), not with XR_ERROR_FORM_FACTOR_UNAVAILABLE at xrGetSystem.
// Only its client log, xrclient_<program>.txt in SteamVR's log folder, says why.
#pragma once

#include <cstdint>
#include <string_view>

namespace venture::xr {
// Whether the loader's runtime is SteamVR: XR_RUNTIME_JSON (Settings > VR
// runtime), else the system's active runtime.
bool steamvr_runtime();
// Whether SteamVR's client log says its last start in this process was refused
// for want of a headset. False when the log cannot be found or read.
bool steamvr_saw_no_headset();
// The same for the text of a client log and the process `pid`.
bool steamvr_reported_no_headset(std::string_view client_log, std::uint32_t pid);
} // namespace venture::xr
