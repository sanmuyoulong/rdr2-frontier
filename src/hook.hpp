#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>

using Hash = std::uint32_t;
using Slot = std::uint64_t;
struct Vec3 { alignas(8) float x; alignas(8) float y; alignas(8) float z; };
static_assert(sizeof(Vec3)==24 && sizeof(void*)==8);

// The ScriptHook ABI uses one 64-bit slot per scalar, including float and BOOL.
extern "C" {
    void nativeInit(Slot hash);
    void nativePush64(Slot value);
    Slot* nativeCall();
}
namespace sh {
template <typename T> inline void push(T value) {
    static_assert(sizeof(T)<=8 && std::is_trivially_copyable_v<T>);
    Slot slot=0;
    std::memcpy(&slot,&value,sizeof(T));
    nativePush64(slot);
}
template <typename R,typename... Args> inline R call(Slot hash,Args... args) {
    nativeInit(hash);
    (push(args),...);
    Slot* result=nativeCall();
    if constexpr (!std::is_void_v<R>) {
        R out{};
        if (result) std::memcpy(&out,result,sizeof(R));
        return out;
    }
}
}
