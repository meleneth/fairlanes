#pragma once
namespace fl::mobile {
inline constexpr char staging_apk_url[] = "https://whirred.io/fairlanes-staging/mobile/fairlanes.apk";
template<class OpenUrl>
bool request_apk_update(OpenUrl open_url) {
  return open_url(staging_apk_url);
}
}
