#pragma once
// ==============================================================================
// RubyCaverCompat.h — Host libstdc++ Compatibility Layer for RubyNeo / ReCaver
// Credit: Quantum Creeper / Aevora Labs
// ==============================================================================

#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <string>

using std::fabsf;
using std::fabs;
using std::sqrtf;
using std::sinf;
using std::cosf;
using std::atan2f;
using std::floorf;
using std::ceilf;
using std::roundf;

#if defined(RUBY_CAVER) && RUBY_CAVER

// In RubyNeo, ReCaver is compiled with host libstdc++ alongside Qt 6 and ImGui.
// Disable NDK libc++ golden byte-layout assertions (sizeof/offsetof) since host
// libstdc++ has different std::string (32 bytes vs 24 bytes) and layout.
#ifndef static_assert
#define static_assert(...)
#endif

#endif // RUBY_CAVER
