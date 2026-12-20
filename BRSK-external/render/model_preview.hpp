#pragma once
// NOTE: the real menu model preview was not part of this export.
// This header keeps the tree compiling. Drop your own implementation in and
// keep the same two entry points (init / shutdown).

namespace model_preview {
    template <class T> inline void init(T&& /*device*/) {}
    inline void shutdown() {}
}