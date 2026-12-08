#include "xr/steamvr_client_log.h"

#include "common/environment.h"
#include "common/json.h"
#include "common/openxr_layers.h"
#include "common/paths.h"
#include "common/process.h"
#include "common/steam_library.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace venture::xr {
namespace {
// The file, or its last `tail_limit` bytes; empty when it cannot be read.
std::string read_text(const std::filesystem::path &file, std::uintmax_t tail_limit) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return {};
  in.seekg(0, std::ios::end);
  const auto size = static_cast<std::uintmax_t>(std::max<std::streamoff>(in.tellg(), 0));
  const auto start = size > tail_limit ? size - tail_limit : 0;
  in.seekg(static_cast<std::streamoff>(start));
  std::string text(static_cast<std::size_t>(size - start), '\0');
  in.read(text.data(), static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<std::size_t>(std::max<std::streamsize>(in.gcount(), 0)));
  return text;
}
// The folders SteamVR's clients log to: VR_LOG_PATH, the "log" entries of
// OpenVR's path registry, then Steam's own logs folder.
std::vector<std::filesystem::path> steamvr_log_dirs() {
  std::vector<std::filesystem::path> out;
  if (const char *dir = environment::getenv("VR_LOG_PATH"); dir && *dir) out.push_back(paths::from_utf8(dir));
  std::vector<std::filesystem::path> registries;
#ifdef _WIN32
  if (const char *local = environment::getenv("LOCALAPPDATA"); local && *local)
    registries.push_back(paths::from_utf8(local) / "openvr/openvrpaths.vrpath");
#else
  if (const char *config = environment::getenv("XDG_CONFIG_HOME"); config && *config)
    registries.push_back(paths::from_utf8(config) / "openvr/openvrpaths.vrpath");
  if (const char *home = environment::getenv("HOME"); home && *home)
    registries.push_back(paths::from_utf8(home) / ".config/openvr/openvrpaths.vrpath");
#endif
  for (const auto &registry : registries) {
    const auto j = Json::parse(read_text(registry, 1 << 20), nullptr, false);
    if (const auto &dirs = field(j, "log"); dirs.is_array())
      for (const auto &entry : dirs)
        if (entry.is_string()) out.push_back(paths::from_utf8(entry.get<std::string>()));
  }
  if (auto steam = steam_library::discover_root(); !steam.empty()) out.push_back(steam / "logs");
  return out;
}
} // namespace

bool steamvr_runtime() {
  std::filesystem::path manifest;
  if (const char *json = environment::getenv("XR_RUNTIME_JSON"); json && *json)
    manifest = paths::from_utf8(json);
  else
    manifest = venture::openxr_layers::active_runtime();
  if (manifest.empty()) return false;
  return environment::steamvr_manifest(paths::utf8(manifest), read_text(manifest, 1 << 16));
}

bool steamvr_saw_no_headset() {
  const auto name = "xrclient_" + paths::utf8(paths::executable().stem()) + ".txt";
  const auto pid = current_process_id();
  for (const auto &dir : steamvr_log_dirs()) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(dir / name, ec)) continue;
    // Each start appends a block; this process's last one is near the end.
    if (steamvr_reported_no_headset(read_text(dir / name, 1 << 18), pid)) return true;
  }
  return false;
}

bool steamvr_reported_no_headset(std::string_view client_log, std::uint32_t pid) {
  // "venture-runtime 2.19.6 startup with PID=33128, config=..."
  const auto marker = std::format("startup with PID={}", pid);
  auto last = std::string_view::npos;
  for (auto at = client_log.find(marker); at != std::string_view::npos; at = client_log.find(marker, at + 1)) {
    const auto next = at + marker.size();
    if (next < client_log.size() && std::isdigit(static_cast<unsigned char>(client_log[next]))) continue;
    last = at;
  }
  if (last == std::string_view::npos) return false;
  // Up to the next start: another venture-runtime process logs to the same file.
  auto block = client_log.substr(last + marker.size());
  block = block.substr(0, block.find("startup with PID="));
  std::string text(block);
  for (auto &c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  // VRInitError_Driver_WirelessHmdNotConnected, VRInitError_Init_HmdNotFound(PresenceFailed),
  // VRInitError_Driver_HmdDisplayNotFound, "Returning HmdNotFound because ...".
  for (std::string_view reason : {"hmdnotconnected", "hmdnotfound", "hmddisplaynotfound"})
    if (text.find(reason) != std::string::npos) return true;
  return false;
}
} // namespace venture::xr
