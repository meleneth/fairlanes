#pragma once

#include <functional>
#include <nlohmann/json_fwd.hpp>

#include "fl/context.hpp"

nlohmann::json completed_recording(
    int overdrive, const std::function<std::function<void()>(fl::context::AccountCtx)>& make_renderer = {});
