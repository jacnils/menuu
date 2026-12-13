#pragma once

#include <layout.hpp>

namespace layout {
    void sync_flags();
    bool is_default();
    void mark_default(bool value);
    void register_image_module();
    void refresh_default();
}
