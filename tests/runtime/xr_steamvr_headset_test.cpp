#include "xr/steamvr_client_log.h"
#include <doctest/doctest.h>
#include <string>

using venture::xr::steamvr_reported_no_headset;

namespace {
// SteamVR 2.19.6's xrclient_venture-runtime.txt on Windows, one block per start.
std::string start(unsigned pid) {
  return "Tue Dec 08 2026 19:30:07.415 [Info] - venture-runtime 2.19.6 startup with PID=" + std::to_string(pid) +
         ", config=C:\\Program Files (x86)\\Steam\\config, runtime=C:\\Program Files "
         "(x86)\\Steam\\steamapps\\common\\SteamVR, arch=win64\n"
         "Tue Dec 08 2026 19:30:07.424 [Info] - vrclient type=VRApplication_OpenXRInstance\n";
}
constexpr const char *kNotConnected =
    "Tue Dec 08 2026 19:30:07.462 [Info] - Received connect response VRInitError_Driver_WirelessHmdNotConnected. "
    "Giving up.\n";
constexpr const char *kPresence =
    "Tue Dec 08 2026 19:29:05.725 [Info] - Returning HmdNotFound because the client-side presence check failed.\n";
}  // namespace

TEST_CASE("SteamVR's client log names a missing headset for this process only") {
  // A Steam Frame not streaming to SteamVR yet.
  CHECK(steamvr_reported_no_headset(start(33128) + kNotConnected, 33128));
  // SteamVR not running, and no headset it could start for.
  CHECK(steamvr_reported_no_headset(start(5344) + kPresence, 5344));
  // Another process's refusal, and a PID that only starts like this one.
  CHECK_FALSE(steamvr_reported_no_headset(start(5344) + kPresence, 33128));
  CHECK_FALSE(steamvr_reported_no_headset(start(331280) + kNotConnected, 33128));
  // An earlier game's refusal before this process started fine.
  CHECK_FALSE(steamvr_reported_no_headset(start(5344) + kPresence + start(33128), 33128));
  // The last start of this process is the one that counts.
  CHECK(steamvr_reported_no_headset(start(33128) + start(5344) + kPresence + start(33128) + kNotConnected, 33128));
  // Another venture-runtime process's refusal after this one started fine.
  CHECK_FALSE(steamvr_reported_no_headset(start(33128) + start(5344) + kNotConnected, 33128));
  CHECK_FALSE(steamvr_reported_no_headset("", 33128));
}
