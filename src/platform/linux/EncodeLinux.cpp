#include "core/AtomicFile.h"
#include "media/Media.h"
#include "render/Renderer.h"
#include <cymcp/process.hpp>
#include <mutex>
#include <thread>

namespace sf {
namespace {
using Progress = std::function<bool(float)>;

cymcp::ProcessOptions encoderOptions(const std::vector<std::string> &arguments) {
    cymcp::ProcessOptions options;
    options.executable = std::filesystem::read_symlink("/proc/self/exe").parent_path()/"bin/ffmpeg";
    if (!std::filesystem::is_regular_file(options.executable))
        options.executable = cymcp::find_executable("ffmpeg");
    if (options.executable.empty()) throw std::runtime_error("FFmpeg is required for video and GIF exports");
    options.arguments = {"-hide_banner", "-nostdin", "-loglevel", "error", "-y"};
    options.arguments.insert(options.arguments.end(), arguments.begin(), arguments.end());
    options.max_line_bytes = 65536;
    options.max_queue_bytes = 1024*1024;
    return options;
}

class Encoder {
    cymcp::Process process;
    std::thread reader;
    std::string errors;
public:
    explicit Encoder(const std::vector<std::string> &args) : process(encoderOptions(args)) {
        reader = std::thread([this] {
            try {
                cymcp::ProcessLine line;
                while (process.next(line))
                    if (errors.size()<65536) errors.append(line.text,0,65536-errors.size());
            } catch (const std::exception &error) { if(errors.empty()) errors=error.what(); }
        });
    }
    ~Encoder() { process.terminate(); if(reader.joinable())reader.join(); }
    void frame(const Image &image) {
        cymcp::Cancellation timeout;
        timeout.deadline = cymcp::Clock::now()+std::chrono::seconds(30);
        process.write(std::string(reinterpret_cast<const char*>(image.pixels.data()),image.pixels.size()),timeout);
    }
    void finish(const Progress &progress) {
        process.close_input();
        while(process.running()) {
            if(progress&&!progress(.98f))throw ExportCancelled();
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        int code=process.wait();
        reader.join();
        if(code)throw std::runtime_error("FFmpeg encoding failed: "+errors);
    }
};

std::vector<std::string> rawVideo(unsigned width,unsigned height,int fps) {
    return {"-f","rawvideo","-pixel_format","bgra","-video_size",
            std::to_string(width)+"x"+std::to_string(height),"-framerate",std::to_string(fps),"-i","pipe:0"};
}
}

void exportVideo(const Project &project,MediaCache &media,Renderer &renderer,const std::string &path,
                 const Progress &progress,ExportRange range) {
    auto extension=sx::Utf8Path(path).extension().string();
    std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return std::tolower(c);});
    if(extension==".avi"){exportAvi(project,media,renderer,path,progress,range);return;}
    project.validate();
    media.resetAudio();
    const double begin=range.from(project),end=range.to(project);
    const int frames=std::max(1,int(std::ceil((end-begin)*project.fps)));
    cymcp::PrivateFile sound("soundtrack.wav", "");
    exportWav(project,media,sx::PathText(sound.path()),[&](float value){return !progress||progress(value*.1f);},range);
    AtomicFile output(path);
    auto args=rawVideo(project.width,project.height,project.fps);
    args.insert(args.end(),{"-i",sx::PathText(sound.path()),"-c:v","libx264","-crf","18","-pix_fmt","yuv420p",
                           "-c:a","aac","-shortest","-movflags","+faststart","-f","mp4",sx::PathText(output.path())});
    Encoder encoder(args);
    for(int n=0;n<frames;++n) {
        if(progress&&!progress(.1f+.85f*float(n)/frames))throw ExportCancelled();
        renderer.render(project,media,begin+double(n)/project.fps,project.width,project.height);
        encoder.frame(renderer.readback());
    }
    encoder.finish(progress);
    if(progress&&!progress(1))throw ExportCancelled();
    output.commit();
}

void exportGif(const Project &project,MediaCache &media,Renderer &renderer,const std::string &path,
               ExportRange range,unsigned width,int fps,const Progress &progress) {
    if(!width||width>8192||fps<1||fps>60)throw std::runtime_error("Invalid GIF settings");
    unsigned height=std::max(1u,unsigned(std::lround(double(width)*project.height/project.width)));
    const double begin=range.from(project),end=range.to(project);
    const int frames=std::max(1,int(std::ceil((end-begin)*fps)));
    AtomicFile output(path);
    auto args=rawVideo(width,height,fps);
    // One palette per frame matches the Windows encoder and keeps memory bounded.
    args.insert(args.end(),{"-vf","split[a][b];[a]palettegen=stats_mode=single[p];[b][p]paletteuse=new=1:dither=sierra2_4a",
                           "-loop","0","-f","gif",sx::PathText(output.path())});
    Encoder encoder(args);
    for(int n=0;n<frames;++n) {
        if(progress&&!progress(.95f*float(n)/frames))throw ExportCancelled();
        renderer.render(project,media,begin+double(n)/fps,width,height);
        encoder.frame(renderer.readback());
    }
    encoder.finish(progress);
    if(progress&&!progress(1))throw ExportCancelled();
    output.commit();
}
} // namespace sf
