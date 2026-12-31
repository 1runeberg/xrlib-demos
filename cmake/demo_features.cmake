# xrlib demo extensions
# Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
# Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
# SPDX-License-Identifier: Apache-2.0

# FB passthrough needs the triangle mesh extension
if(EXCLUDE_FB_TRIANGLE_MESH)
    set(EXCLUDE_FB_PASSTHROUGH ON)
endif()

# Set compile definitions for the extensions we excluded from xrlib
foreach(EXTENSION IN ITEMS KHR_VISIBILITY_MASK EXT_HAND_TRACKING FB_PASSTHROUGH FB_TRIANGLE_MESH FB_DISPLAY_REFRESH)
    if(EXCLUDE_${EXTENSION})
        add_compile_definitions(EXCLUDE_${EXTENSION})
    endif()
endforeach()
