#pragma once

#include "runtime/log_callback.h"

namespace edui_plus::scaleform_resource_patch {

// Both plugins verify the current client before using its UI interfaces.
void initialize(runtime::log_callback log) noexcept;

} // namespace edui_plus::scaleform_resource_patch
