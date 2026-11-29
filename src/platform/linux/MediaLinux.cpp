#include "media/Media.h"
#include "core/AtomicFile.h"
#include "render/Renderer.h"
#include "render/Color.h"
#include <SDL.h>
#include <png.h>
#include <gif_lib.h>
#include <cymcp/process.hpp>
#include <fstream>
#include <sstream>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/pixdesc.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
}
namespace sf {
namespace {
void avcheck(int code,const char *what){if(code<0){char message[AV_ERROR_MAX_STRING_SIZE];av_strerror(code,message,sizeof(message));throw std::runtime_error(std::string(what)+": "+message);}}
struct AudioDecoder {
    AVFormatContext *format=nullptr;AVCodecContext *codec=nullptr;SwrContext *resampler=nullptr;
    AVPacket *packet=av_packet_alloc();AVFrame *frame=av_frame_alloc();
    ~AudioDecoder(){av_frame_free(&frame);av_packet_free(&packet);swr_free(&resampler);avcodec_free_context(&codec);avformat_close_input(&format);}
};
static std::unique_ptr<PcmMapping> mapPcm(const std::filesystem::path &path, uint64_t fingerprint) {
    auto result = std::make_unique<PcmMapping>();
    result->file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                               OPEN_EXISTING, 0, nullptr);
    if (result->file == INVALID_HANDLE_VALUE)
        return {};
    LARGE_INTEGER bytes{};
    if (!GetFileSizeEx(result->file, &bytes) || bytes.QuadPart < 24)
        return {};
    result->mapping = CreateFileMappingW(result->file, nullptr, PAGE_READONLY, 0, 0, nullptr);
    if (!result->mapping)
        return {};
    result->view = MapViewOfFile(result->mapping, FILE_MAP_READ, 0, 0, 0);
    if (!result->view)
        return {};
    auto header = static_cast<const uint64_t *>(result->view);
    if (header[0] != 0x314d43504653ull || header[1] != fingerprint || header[2] % 2 ||
        header[2] > (uint64_t(bytes.QuadPart) - 24) / 4 || header[2] * 4 + 24 != uint64_t(bytes.QuadPart))
        return {};
    result->count = size_t(header[2]);
    result->data = reinterpret_cast<const float *>(header + 3);
    return result;
}
void decodeAudioFile(const std::string &path, const std::function<void(const float *,size_t)> &append){
    AudioDecoder d;avcheck(avformat_open_input(&d.format,path.c_str(),nullptr,nullptr),"Open audio");avcheck(avformat_find_stream_info(d.format,nullptr),"Read audio streams");
    int stream=av_find_best_stream(d.format,AVMEDIA_TYPE_AUDIO,-1,-1,nullptr,0);if(stream<0)return;
    auto *parameters=d.format->streams[stream]->codecpar;auto *decoder=avcodec_find_decoder(parameters->codec_id);if(!decoder)throw std::runtime_error("Audio codec unavailable");
    d.codec=avcodec_alloc_context3(decoder);avcheck(avcodec_parameters_to_context(d.codec,parameters),"Audio parameters");d.codec->thread_count=1;avcheck(avcodec_open2(d.codec,decoder,nullptr),"Audio decoder");
    AVChannelLayout stereo=AV_CHANNEL_LAYOUT_STEREO;
    avcheck(swr_alloc_set_opts2(&d.resampler,&stereo,AV_SAMPLE_FMT_FLT,48000,&d.codec->ch_layout,d.codec->sample_fmt,d.codec->sample_rate,0,nullptr),"Audio conversion");avcheck(swr_init(d.resampler),"Audio resampler");
    auto receive=[&]{while(true){int result=avcodec_receive_frame(d.codec,d.frame);if(result==AVERROR(EAGAIN)||result==AVERROR_EOF)break;avcheck(result,"Decode audio");
        int count=swr_get_out_samples(d.resampler,d.frame->nb_samples);std::vector<float> samples(size_t(count)*2);uint8_t *output=reinterpret_cast<uint8_t*>(samples.data());
        int frames=swr_convert(d.resampler,&output,count,const_cast<const uint8_t**>(d.frame->extended_data),d.frame->nb_samples);avcheck(frames,"Resample audio");
        append(samples.data(),size_t(frames)*2);av_frame_unref(d.frame);
    }};
    while(av_read_frame(d.format,d.packet)>=0){if(d.packet->stream_index==stream){avcheck(avcodec_send_packet(d.codec,d.packet),"Audio packet");receive();}av_packet_unref(d.packet);}
    avcheck(avcodec_send_packet(d.codec,nullptr),"Flush audio decoder");receive();
    for(;;){int count=swr_get_out_samples(d.resampler,0);if(count<=0)break;std::vector<float> samples(size_t(count)*2);uint8_t *output=reinterpret_cast<uint8_t*>(samples.data());int frames=swr_convert(d.resampler,&output,count,nullptr,0);avcheck(frames,"Flush audio resampler");if(!frames)break;append(samples.data(),size_t(frames)*2);}

}

}
struct MediaAsset::Decoder {
    AVFormatContext *format=nullptr;AVCodecContext *codec=nullptr;AVPacket *packet=av_packet_alloc();AVFrame *decoded=av_frame_alloc();SwsContext *convert=nullptr;
    int stream=-1;bool ended=false;double timestamp=-1;
    ~Decoder(){sws_freeContext(convert);av_frame_free(&decoded);av_packet_free(&packet);avcodec_free_context(&codec);avformat_close_input(&format);}
    bool next(){for(;;){int result=avcodec_receive_frame(codec,decoded);if(result==0){auto pts=decoded->best_effort_timestamp;timestamp=pts==AV_NOPTS_VALUE?0:pts*av_q2d(format->streams[stream]->time_base);if(format->streams[stream]->start_time!=AV_NOPTS_VALUE)timestamp-=format->streams[stream]->start_time*av_q2d(format->streams[stream]->time_base);return true;}if(result==AVERROR_EOF||ended)return false;if(result!=AVERROR(EAGAIN))avcheck(result,"Decode video");
        int read;while((read=av_read_frame(format,packet))>=0&&packet->stream_index!=stream)av_packet_unref(packet);
        if(read<0){avcheck(avcodec_send_packet(codec,nullptr),"Flush video");ended=true;}else{avcheck(avcodec_send_packet(codec,packet),"Video packet");av_packet_unref(packet);}
    }}
    void pixels(Image &image){image.width=decoded->width;image.height=decoded->height;image.pixels.resize(size_t(image.width)*image.height*4);auto fmt=AVPixelFormat(decoded->format);
        convert=sws_getCachedContext(convert,decoded->width,decoded->height,fmt,decoded->width,decoded->height,AV_PIX_FMT_BGRA,SWS_BILINEAR|SWS_ACCURATE_RND|SWS_FULL_CHR_H_INT,nullptr,nullptr,nullptr);if(!convert)throw std::runtime_error("Video color conversion unavailable");
        const int *coefficients=sws_getCoefficients(decoded->colorspace==AVCOL_SPC_BT709?SWS_CS_ITU709:SWS_CS_ITU601);sws_setColorspaceDetails(convert,coefficients,decoded->color_range==AVCOL_RANGE_JPEG,coefficients,1,0,1<<16,1<<16);
        uint8_t *out=image.pixels.data();int stride=int(image.width*4);sws_scale(convert,decoded->data,decoded->linesize,0,decoded->height,&out,&stride);
        auto *description=av_pix_fmt_desc_get(fmt);if(description&&description->comp[0].depth>8){
            auto *precision=sws_getContext(decoded->width,decoded->height,fmt,decoded->width,decoded->height,AV_PIX_FMT_RGBA64LE,SWS_POINT,nullptr,nullptr,nullptr);if(!precision)throw std::runtime_error("High precision image conversion unavailable");
            std::vector<uint16_t> samples(size_t(image.width)*image.height*4);uint8_t *p=reinterpret_cast<uint8_t*>(samples.data());int row=image.width*8;sws_scale(precision,decoded->data,decoded->linesize,0,decoded->height,&p,&row);sws_freeContext(precision);image.rgba.resize(samples.size());for(size_t n=0;n<samples.size();++n)image.rgba[n]=samples[n]/65535.f;
        }
    }
};
PcmMapping::~PcmMapping(){if(view)UnmapViewOfFile(view);if(mapping)CloseHandle(mapping);if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
void MediaAsset::open(const std::string &source,const std::filesystem::path &cacheDirectory,bool decodeAudio){
    path=source;error.clear();auto extension=sx::Utf8Path(path).extension().string();std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return std::tolower(c);});
    image=extension==".png"||extension==".jpg"||extension==".jpeg"||extension==".bmp"||extension==".tif"||extension==".tiff"||extension==".exr";
    if(extension==".exr"){frame=readExr(path);thumbnail=frame;video=true;return;}
    reader=std::make_shared<Decoder>();auto &d=*reader;avcheck(avformat_open_input(&d.format,path.c_str(),nullptr,nullptr),"Open media");avcheck(avformat_find_stream_info(d.format,nullptr),"Read media streams");
    duration=d.format->duration==AV_NOPTS_VALUE?0:double(d.format->duration)/AV_TIME_BASE;
    hasAudio=av_find_best_stream(d.format,AVMEDIA_TYPE_AUDIO,-1,-1,nullptr,0)>=0;
    d.stream=av_find_best_stream(d.format,AVMEDIA_TYPE_VIDEO,-1,-1,nullptr,0);video=d.stream>=0;
    if(video){auto *parameters=d.format->streams[d.stream]->codecpar;auto *decoder=avcodec_find_decoder(parameters->codec_id);if(!decoder)throw std::runtime_error("Video codec unavailable");d.codec=avcodec_alloc_context3(decoder);avcheck(avcodec_parameters_to_context(d.codec,parameters),"Video parameters");d.codec->thread_count=2;avcheck(avcodec_open2(d.codec,decoder,nullptr),"Video decoder");if(d.next()){d.pixels(frame);codedWidth=frame.width;codedHeight=frame.height;thumbnail=frame;lastTime=std::max(0.,d.timestamp);}}
    if(hasAudio&&decodeAudio){
        uint64_t fingerprint=14695981039346656037ull;
        auto sourcePath=std::filesystem::weakly_canonical(sx::Utf8Path(path));
        auto stamp=sx::PathText(sourcePath)+"|"+std::to_string(std::filesystem::file_size(sourcePath))+"|"+std::to_string(std::filesystem::last_write_time(sourcePath).time_since_epoch().count());
        for(unsigned char c:stamp)fingerprint=(fingerprint^c)*1099511628211ull;
        std::filesystem::path cachePath;
        if(!cacheDirectory.empty()){
            std::filesystem::create_directories(cacheDirectory);
            cachePath=cacheDirectory/(std::to_string(fingerprint)+".sfpcm");
            diskPcm=mapPcm(cachePath,fingerprint);
        }
        if(!diskPcm){
            std::unique_ptr<AtomicFile> output;
            std::ofstream stream;
            uint64_t count=0;
            if(!cachePath.empty()){
                output=std::make_unique<AtomicFile>(sx::PathText(cachePath));
                stream.open(output->path(),std::ios::binary);
                uint64_t header[]={0x314d43504653ull,fingerprint,0};
                stream.write(reinterpret_cast<const char*>(header),sizeof(header));
                if(!stream)throw std::runtime_error("PCM cache creation failed");
            }
            decodeAudioFile(path,[&](const float *samples,size_t size){
                if(output){stream.write(reinterpret_cast<const char*>(samples),size*sizeof(float));if(!stream)throw std::runtime_error("PCM cache write failed");}
                else {if(pcm.size()+size>128*1024*1024)throw std::runtime_error("PCM RAM cache exceeds 512 MiB");pcm.insert(pcm.end(),samples,samples+size);}
                count+=size;
            });
            if(output){
                stream.seekp(16);stream.write(reinterpret_cast<const char*>(&count),sizeof(count));stream.close();
                if(!stream)throw std::runtime_error("PCM cache finalization failed");
                output->commit();diskPcm=mapPcm(cachePath,fingerprint);
                if(!diskPcm)throw std::runtime_error("Invalid PCM cache after writing");
            }
        }
        peaks.assign((samples()/2+479)/480,0);
        for(size_t i=0;i<samples()/2;++i)peaks[i/480]=std::max(peaks[i/480],std::max(std::abs(sample(i*2)),std::abs(sample(i*2+1))));
        for(float peak:peaks)peakCeiling=std::max(peakCeiling,peak);
        if(duration<=0)duration=samples()/96000.;
    }
    if(!video&&!hasAudio)throw std::runtime_error("No decodable video or audio track");
}
const Image &MediaAsset::at(double seconds){
    if(image||!video||!reader)return frame;auto &d=*reader;seconds=std::max(0.,seconds);
    if(lastRequest>=0&&(seconds<lastRequest-.00001||seconds-lastRequest>1.0)){
        auto *stream=d.format->streams[d.stream];int64_t stamp=int64_t(seconds/av_q2d(stream->time_base));if(stream->start_time!=AV_NOPTS_VALUE)stamp+=stream->start_time;
        avcheck(av_seek_frame(d.format,d.stream,stamp,AVSEEK_FLAG_BACKWARD),"Seek video");avcodec_flush_buffers(d.codec);d.ended=false;lastTime=-1;++seeks;
    }
    lastRequest=seconds;
    while(lastTime+1e-6<seconds&&d.next()){d.pixels(frame);lastTime=std::max(0.,d.timestamp);}
    return frame;
}
bool AudioOutput::available(){if(device)return true;failure.clear();if(!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)&&SDL_InitSubSystem(SDL_INIT_AUDIO)){failure=SDL_GetError();return false;}SDL_AudioSpec wanted{},got{};wanted.freq=48000;wanted.format=AUDIO_F32SYS;wanted.channels=2;wanted.samples=blockFrames;device=SDL_OpenAudioDevice(chosenDevice().empty()?nullptr:chosenDevice().c_str(),0,&wanted,&got,0);if(!device)failure=std::string("No sound output: ")+SDL_GetError();return device!=0;}
std::vector<std::string> AudioOutput::devices(){SDL_InitSubSystem(SDL_INIT_AUDIO);std::vector<std::string> result;for(int n=0;n<SDL_GetNumAudioDevices(0);++n)result.emplace_back(SDL_GetAudioDeviceName(n,0));return result;}
std::string &AudioOutput::chosenDevice(){static std::string name;return name;}
void AudioOutput::close(){running=false;if(device)SDL_CloseAudioDevice(std::exchange(device,0));}
AudioOutput::~AudioOutput(){close();}
void AudioOutput::start(double t){close();origin=t;queued=0;running=available();if(running)SDL_PauseAudioDevice(device,0);}
void AudioOutput::stop(){running=false;if(device)SDL_ClearQueuedAudio(device);}
double AudioOutput::time()const{return !device||!running?origin:origin+(queued-std::min<uint64_t>(queued,SDL_GetQueuedAudioSize(device)/8))/48000.;}
void AudioOutput::pump(const Project &p,MediaCache &media){if(!running||!device)return;while(SDL_GetQueuedAudioSize(device)<blockCount*blockFrames*8){std::vector<float> mix;media.mix(p,origin+queued/48000.,blockFrames,mix);if(SDL_QueueAudio(device,mix.data(),mix.size()*sizeof(float))){failure=SDL_GetError();close();return;}queued+=blockFrames;analysis.channelCount=2;analysis.waveformCount=blockFrames;analysis.peak={};analysis.rms={};for(unsigned n=0;n<blockFrames;++n){analysis.waveform[n]=(mix[n*2]+mix[n*2+1])*.5f;for(int ch=0;ch<2;++ch){analysis.peak[ch]=std::max(analysis.peak[ch],std::abs(mix[n*2+ch]));analysis.rms[ch]+=mix[n*2+ch]*mix[n*2+ch];}}for(int ch=0;ch<2;++ch)analysis.rms[ch]=std::sqrt(analysis.rms[ch]/blockFrames);++analysis.sequence;}}
void writePng(const Image &image,const std::string &path){if(!image.width||!image.height||image.pixels.size()!=size_t(image.width)*image.height*4)throw std::runtime_error("Invalid PNG dimensions");AtomicFile output(path);png_image png{};png.version=PNG_IMAGE_VERSION;png.width=image.width;png.height=image.height;png.format=PNG_FORMAT_BGRA;if(!png_image_write_to_file(&png,output.path().c_str(),0,image.pixels.data(),0,nullptr)){std::string error=png.message;png_image_free(&png);throw std::runtime_error("PNG write: "+error);}png_image_free(&png);output.commit();}
void writePng16(const FloatImage &image,const std::string &path){if(!image.width||!image.height||image.rgba.size()!=size_t(image.width)*image.height*4)throw std::runtime_error("Invalid PNG16 dimensions");std::vector<uint16_t> pixels(image.rgba.size());for(size_t n=0;n<pixels.size();n+=4){auto rgb=convertColor({image.rgba[n],image.rgba[n+1],image.rgba[n+2]},image.colorSpace,"srgb");for(int ch=0;ch<4;++ch){float value=ch==3?image.rgba[n+3]:rgb[ch];if(!std::isfinite(value))throw std::runtime_error("PNG: non-finite value");pixels[n+ch]=uint16_t(std::lround(std::clamp(value,0.f,1.f)*65535));}}
    AtomicFile output(path);FILE *file=fopen(output.path().c_str(),"wb");if(!file)throw std::runtime_error("Cannot create PNG16");auto *png=png_create_write_struct(PNG_LIBPNG_VER_STRING,nullptr,nullptr,nullptr);auto *info=png?png_create_info_struct(png):nullptr;if(!png||!info){if(png)png_destroy_write_struct(&png,nullptr);fclose(file);throw std::runtime_error("PNG16 allocation");}if(setjmp(png_jmpbuf(png))){png_destroy_write_struct(&png,&info);fclose(file);throw std::runtime_error("PNG16 encoding failed");}png_init_io(png,file);png_set_IHDR(png,info,image.width,image.height,16,PNG_COLOR_TYPE_RGBA,PNG_INTERLACE_NONE,PNG_COMPRESSION_TYPE_DEFAULT,PNG_FILTER_TYPE_DEFAULT);png_write_info(png,info);png_set_swap(png);for(unsigned y=0;y<image.height;++y)png_write_row(png,reinterpret_cast<png_bytep>(pixels.data()+size_t(y)*image.width*4));png_write_end(png,info);png_destroy_write_struct(&png,&info);if(fclose(file))throw std::runtime_error("PNG16 close failed");output.commit();
}
} // namespace sf
