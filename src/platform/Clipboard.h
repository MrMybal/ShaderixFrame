#pragma once
#include <string>
namespace sf {
struct Image;
namespace platform { bool copyImage(const Image &,std::string &error); }
}
