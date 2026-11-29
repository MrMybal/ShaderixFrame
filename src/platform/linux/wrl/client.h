#pragma once
#include <dxvk/unknwn.h>
#include <memory>
#include <utility>
namespace Microsoft::WRL {
// Native DXVK interfaces retain COM reference counting on Linux.
template<class T> class ComPtr {
    T *value = nullptr;
public:
    ComPtr() = default;
    ComPtr(std::nullptr_t) {}
    ComPtr(T *p) : value(p) { if (value) value->AddRef(); }
    ComPtr(const ComPtr &p) : ComPtr(p.value) {}
    ComPtr(ComPtr &&p) noexcept : value(std::exchange(p.value, nullptr)) {}
    ~ComPtr() { Reset(); }
    ComPtr &operator=(const ComPtr &p) { if (this != std::addressof(p)) { ComPtr copy(p); std::swap(value, copy.value); } return *this; }
    ComPtr &operator=(ComPtr &&p) noexcept { if (this != std::addressof(p)) { Reset(); value = std::exchange(p.value, nullptr); } return *this; }
    ComPtr &operator=(T *p) { ComPtr copy(p); std::swap(value, copy.value); return *this; }
    ComPtr &operator=(std::nullptr_t) { Reset(); return *this; }
    T *Get() const { return value; }
    T *operator->() const { return value; }
    explicit operator bool() const { return value != nullptr; }
    T **GetAddressOf() { return &value; }
    T **ReleaseAndGetAddressOf() { Reset(); return &value; }
    T **operator&() { return ReleaseAndGetAddressOf(); }
    void Reset() { if (auto *p = std::exchange(value, nullptr)) p->Release(); }
    void Attach(T *p) { Reset(); value = p; }
    T *Detach() { return std::exchange(value, nullptr); }
    template<class U> HRESULT As(ComPtr<U> *p) const { return value->QueryInterface(__uuidof(U), reinterpret_cast<void **>(p->ReleaseAndGetAddressOf())); }
};
}
#ifndef IID_PPV_ARGS
#define IID_PPV_ARGS(pp) __uuidof_var(**(pp)), reinterpret_cast<void **>(pp)
#endif
