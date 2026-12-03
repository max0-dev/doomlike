#pragma once
#include <memory>

namespace DoomlikeCore {
    template<typename T>
    using HardRef = std::shared_ptr<T>;
}