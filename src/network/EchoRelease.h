#pragma once

#include <cstring>

// EchoThai release number N: release tags are "et-<N>", firmware versions end in
// "<x.y.z>-et<N>" (see [crosspoint] echo_release in platformio.ini).
namespace echo_release {

namespace detail {
// Digits at s, up to the end or a non-digit; -1 when there are none.
inline int digits(const char* s, const char** end) {
  int n = 0;
  const char* p = s;
  while (*p >= '0' && *p <= '9' && n < 100000) n = n * 10 + (*p++ - '0');
  *end = p;
  return p == s ? -1 : n;
}
}  // namespace detail

// "et-<N>" exactly; anything else (CrossPoint Thai th-<N>, upstream tags) is -1.
inline int fromTag(const char* tag) {
  if (!tag || strncmp(tag, "et-", 3) != 0) return -1;
  const char* end = nullptr;
  const int n = detail::digits(tag + 3, &end);
  return *end == '\0' ? n : -1;
}

// N after the first "-et" in a firmware version; -1 when absent.
inline int fromVersion(const char* version) {
  const char* et = version ? strstr(version, "-et") : nullptr;
  if (!et) return -1;
  const char* end = nullptr;
  return detail::digits(et + 3, &end);
}

// True when latestTag is a later EchoThai release than the running firmware. An RC
// build of the same N is older than the release.
inline bool isNewer(const char* latestTag, const char* currentVersion) {
  const int latest = fromTag(latestTag);
  const int current = fromVersion(currentVersion);
  if (latest < 0 || current < 0) return false;
  if (latest != current) return latest > current;
  return strstr(currentVersion, "-rc") != nullptr;
}

}  // namespace echo_release
