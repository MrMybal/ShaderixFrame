#include "platform/Clipboard.h"
#include "media/Media.h"
#include <cymcp/process.hpp>
#include <fstream>
namespace sf::platform {
namespace {
struct Selection { std::unique_ptr<cymcp::PrivateFile> file; std::unique_ptr<cymcp::Process> process; };
Selection clipboard;
std::filesystem::path program(const char *name){auto bundled=std::filesystem::read_symlink("/proc/self/exe").parent_path()/"bin"/name;return std::filesystem::is_regular_file(bundled)?bundled:cymcp::find_executable(name);}
}
bool copyImage(const Image &image,std::string &error){
    try {
        auto file=std::make_unique<cymcp::PrivateFile>("clipboard.png","");writePng(image,file->path().string());
        cymcp::ProcessOptions options;
        if(const char *display=getenv("WAYLAND_DISPLAY");display&&*display){options.executable=program("wl-copy");options.arguments={"--foreground","--type","image/png"};}
        else {options.executable=program("xclip");options.arguments={"-quiet","-selection","clipboard","-t","image/png","-i",file->path().string()};}
        if(options.executable.empty())throw std::runtime_error("Image clipboard requires xclip on X11 or wl-copy on Wayland");
        auto process=std::make_unique<cymcp::Process>(options);
        if(options.executable.filename()=="wl-copy"){std::ifstream input(file->path(),std::ios::binary);process->write(std::string(std::istreambuf_iterator<char>(input),{}));}
        process->close_input();Sleep(25);
        if(!process->running())throw std::runtime_error("Image clipboard could not connect to the desktop session");
        clipboard.process=std::move(process);clipboard.file=std::move(file);return true;
    } catch(const std::exception &failure){error=failure.what();return false;}
}
}
