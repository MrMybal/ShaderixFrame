#include "ui/NativeControls.h"
namespace sf {
cymcp::Json nativeWindows(const std::vector<DWORD> &) { return {{"windows",cymcp::Json::array()},{"supported",false},{"reason","Native plugin accessibility requires an AT-SPI adapter on Linux"}}; }
cymcp::Json nativeControls(const std::vector<DWORD> &, const cymcp::Json &) { throw cymcp::Error("AccessDenied","No accessible plugin window is exposed by this Linux backend"); }
cymcp::Json nativeControl(const std::vector<DWORD> &, const cymcp::Json &) { throw cymcp::Error("AccessDenied","No accessible plugin window is exposed by this Linux backend"); }
}
