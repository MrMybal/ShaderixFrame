#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <cerrno>
#include <codecvt>
#include <locale>
#include <mutex>
#include <map>
#include <vector>
#include <sstream>
#include <fstream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/syscall.h>
#include <signal.h>
#include <dlfcn.h>
#include <glib.h>
#include <spawn.h>
#include <poll.h>
#include <atomic>
extern char **environ;
namespace {
std::string utf8(const std::wstring &s) { return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(s); }
std::wstring wide(const std::string &s) { return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(s); }
struct Resource { enum Kind {file,mapping,process} kind; int fd=-1; pid_t pid=0; size_t bytes=0; bool writable=false, child=false, done=false; int status=0; };
thread_local DWORD lastError=0;
Resource *resource(HANDLE h) { return h && h!=INVALID_HANDLE_VALUE ? static_cast<Resource*>(h) : nullptr; }
std::mutex viewsMutex;
std::map<const void*,size_t> views;
uint64_t born(pid_t pid) {
    std::ifstream input("/proc/"+std::to_string(pid)+"/stat");std::string s;std::getline(input,s);
    auto end=s.rfind(')');if(end==std::string::npos)return 0;
    std::istringstream fields(s.substr(end+2));std::string field;
    for(int n=3;n<=22;++n)if(!(fields>>field))return 0;
    return std::stoull(field);
}
bool exited(Resource *r) {
    if(r->done)return true;
    if(r->child) { int status=0;pid_t result=waitpid(r->pid,&status,WNOHANG);if(result==r->pid){r->done=true;r->status=WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);return true;} }
    return kill(r->pid,0)<0 && errno==ESRCH;
}
std::vector<std::string> split(const std::wstring &command) {
    std::vector<std::string> out;std::wstring arg;bool quoted=false,started=false;
    for(size_t i=0;i<command.size();++i) {
        wchar_t c=command[i];
        if(c==L'\\') {size_t n=0;while(i<command.size()&&command[i]==L'\\'){++n;++i;}if(i<command.size()&&command[i]==L'"'){arg.append(n/2,L'\\');if(n%2)arg+=L'"';else quoted=!quoted;}else{arg.append(n,L'\\');--i;}started=true;}
        else if(c==L'"'){quoted=!quoted;started=true;}
        else if(iswspace(c)&&!quoted){if(started){out.push_back(utf8(arg));arg.clear();started=false;}}
        else {arg+=c;started=true;}
    }
    if(quoted)throw std::runtime_error("Unterminated process argument");
    if(started)out.push_back(utf8(arg));return out;
}
bool launch(const std::vector<std::string> &args,const std::string &cwd,PROCESS_INFORMATION *info,int output=-1) {
    if(args.empty())return false;
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(const_cast<char*>(arg.c_str()));argv.push_back(nullptr);
    posix_spawn_file_actions_t actions;posix_spawn_file_actions_init(&actions);
    int result=0;
    if(!cwd.empty())result=posix_spawn_file_actions_addchdir_np(&actions,cwd.c_str());
    if(!result&&output>=0)result=posix_spawn_file_actions_adddup2(&actions,output,STDOUT_FILENO);
    pid_t pid=0;
    if(!result)result=posix_spawnp(&pid,argv[0],&actions,nullptr,argv.data(),environ);
    posix_spawn_file_actions_destroy(&actions);
    if(result){lastError=result;return false;}
    auto *r=new Resource{Resource::process};r->pid=pid;r->child=true;
    if(info){info->hProcess=r;info->dwProcessId=pid;}else {std::thread([r]{waitpid(r->pid,nullptr,0);delete r;}).detach();}
    return true;
}
std::string dialog(bool save,bool folder,const std::string &title) {
    int pipes[2];if(pipe2(pipes,O_CLOEXEC))return {};
    std::error_code ignored;
    auto executable = std::filesystem::read_symlink("/proc/self/exe", ignored).parent_path() / "bin/zenity";
    std::vector<std::string> args{std::filesystem::is_regular_file(executable) ? executable.string() : "zenity","--file-selection","--title="+title};
    if(save){args.push_back("--save");args.push_back("--confirm-overwrite");}if(folder)args.push_back("--directory");
    PROCESS_INFORMATION info{};bool ok=launch(args,{},&info,pipes[1]);close(pipes[1]);std::string result;char b[4096];ssize_t n;
    while(ok&&(n=read(pipes[0],b,sizeof(b)))>0){if(result.size()+n>32768){TerminateProcess(info.hProcess,1);ok=false;break;}result.append(b,n);}close(pipes[0]);
    if(info.hProcess){WaitForSingleObject(info.hProcess,INFINITE);DWORD code=1;GetExitCodeProcess(info.hProcess,&code);ok=ok&&!code;CloseHandle(info.hProcess);}
    while(!result.empty()&&(result.back()=='\n'||result.back()=='\r'))result.pop_back();return ok?result:std::string{};
}
}
DWORD GetCurrentProcessId(){return getpid();}
uint64_t GetTickCount64(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
HANDLE GetCurrentProcess(){static Resource self{Resource::process};self.pid=getpid();return &self;}
DWORD GetProcessId(HANDLE h){auto*r=resource(h);return r?r->pid:0;}
HANDLE OpenProcess(DWORD,BOOL,DWORD pid){if(!born(pid))return nullptr;auto*r=new Resource{Resource::process};r->pid=pid;return r;}
BOOL GetProcessTimes(HANDLE h,FILETIME*c,FILETIME*e,FILETIME*k,FILETIME*u){auto*r=resource(h);uint64_t start=r?born(r->pid):0;if(!start)return false;*c={DWORD(start),DWORD(start>>32)};*e=*k=*u={0,0};return true;}
BOOL CloseHandle(HANDLE h){auto*r=resource(h);if(!r)return false;if(r->fd>=0)close(r->fd);if(r->kind==Resource::process&&r->child&&!r->done){if(!exited(r)){std::thread([pid=r->pid]{waitpid(pid,nullptr,0);}).detach();}}delete r;return true;}
BOOL TerminateProcess(HANDLE h,UINT){auto*r=resource(h);return r&&r->child&&kill(r->pid,SIGKILL)==0;}
DWORD WaitForSingleObject(HANDLE h,DWORD ms){auto*r=resource(h);if(!r)return DWORD(-1);auto end=GetTickCount64()+ms;do{if(exited(r))return WAIT_OBJECT_0;if(!ms)break;Sleep(1);}while(ms==INFINITE||GetTickCount64()<end);return WAIT_TIMEOUT;}
BOOL GetExitCodeProcess(HANDLE h,DWORD*code){auto*r=resource(h);if(!r)return false;*code=exited(r)?r->status:259;return true;}
DWORD GetLastError(){return lastError;}
HANDLE CreateFileW(const std::filesystem::path&p,DWORD access,DWORD,void*,DWORD creation,DWORD,HANDLE){int flags=(access&GENERIC_WRITE)?((access&GENERIC_READ)?O_RDWR:O_WRONLY):O_RDONLY;if(creation==CREATE_NEW)flags|=O_CREAT|O_EXCL;else if(creation==CREATE_ALWAYS)flags|=O_CREAT|O_TRUNC;int fd=open(p.c_str(),flags|O_CLOEXEC,0600);if(fd<0){lastError=errno==EEXIST?ERROR_FILE_EXISTS:errno;return INVALID_HANDLE_VALUE;}auto*r=new Resource{Resource::file};r->fd=fd;return r;}
HANDLE CreateFileMappingW(HANDLE h,void*,DWORD protection,DWORD high,DWORD low,const wchar_t*){auto*f=resource(h);if(!f)return nullptr;uint64_t bytes=(uint64_t(high)<<32)|low;struct stat st{};if(fstat(f->fd,&st))return nullptr;if(bytes&&ftruncate(f->fd,bytes))return nullptr;auto*r=new Resource{Resource::mapping};r->fd=fcntl(f->fd,F_DUPFD_CLOEXEC,0);r->bytes=bytes?bytes:st.st_size;r->writable=protection==PAGE_READWRITE;if(r->fd<0){delete r;return nullptr;}return r;}
void *MapViewOfFile(HANDLE h,DWORD access,DWORD high,DWORD low,size_t bytes){auto*r=resource(h);if(!r)return nullptr;uint64_t offset=(uint64_t(high)<<32)|low;if(!bytes)bytes=r->bytes-offset;void*p=mmap(nullptr,bytes,PROT_READ|((access!=FILE_MAP_READ&&r->writable)?PROT_WRITE:0),MAP_SHARED,r->fd,offset);if(p==MAP_FAILED)return nullptr;std::lock_guard lock(viewsMutex);views[p]=bytes;return p;}
BOOL UnmapViewOfFile(const void*p){std::lock_guard lock(viewsMutex);auto i=views.find(p);if(i==views.end())return false;bool ok=!munmap(const_cast<void*>(p),i->second);views.erase(i);return ok;}
BOOL GetFileSizeEx(HANDLE h,LARGE_INTEGER*n){auto*r=resource(h);struct stat s{};if(!r||fstat(r->fd,&s))return false;n->QuadPart=s.st_size;return true;}
BOOL DeleteFileW(const std::filesystem::path&p){return unlink(p.c_str())==0;}
BOOL MoveFileExW(const std::filesystem::path&a,const std::filesystem::path&b,DWORD flags){if(flags&MOVEFILE_WRITE_THROUGH){int fd=open(a.c_str(),O_RDONLY|O_CLOEXEC);if(fd<0)return false;bool ok=fsync(fd)==0;close(fd);if(!ok)return false;}int result=(flags&MOVEFILE_REPLACE_EXISTING)?rename(a.c_str(),b.c_str()):syscall(SYS_renameat2,AT_FDCWD,a.c_str(),AT_FDCWD,b.c_str(),1);if(result)return false;if(flags&MOVEFILE_WRITE_THROUGH){auto parent=b.parent_path().empty()?std::filesystem::path("."):b.parent_path();int fd=open(parent.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)return false;result=fsync(fd);close(fd);}return result==0;}
DWORD GetTempPathW(DWORD n,wchar_t*out){auto s=wide(std::filesystem::temp_directory_path().string()+"/");if(n<=s.size())return s.size()+1;wcscpy(out,s.c_str());return s.size();}
UINT GetTempFileNameW(const wchar_t*dir,const wchar_t*prefix,UINT,wchar_t*out){auto s=utf8(std::wstring(dir)+prefix+L"XXXXXX");std::vector<char>b(s.begin(),s.end());b.push_back(0);int fd=mkstemp(b.data());if(fd<0)return 0;close(fd);wcscpy(out,wide(b.data()).c_str());return 1;}
DWORD GetModuleFileNameW(HMODULE,wchar_t*out,DWORD n){std::vector<char>b(32768);auto count=readlink("/proc/self/exe",b.data(),b.size());if(count<0)return 0;auto s=wide(std::string(b.data(),count));if(n<=s.size())return 0;wcscpy(out,s.c_str());return s.size();}
DWORD GetEnvironmentVariableW(const wchar_t*key,wchar_t*out,DWORD n){const char*value=getenv(utf8(key).c_str());if(!value)return 0;auto s=wide(value);if(out&&n>s.size())wcscpy(out,s.c_str());return !out||n<=s.size()?s.size()+1:s.size();}
BOOL SetEnvironmentVariableW(const wchar_t*k,const wchar_t*v){return v?setenv(utf8(k).c_str(),utf8(v).c_str(),1)==0:unsetenv(utf8(k).c_str())==0;}
BOOL CreateProcessW(const std::filesystem::path&,wchar_t*line,void*,void*,BOOL,DWORD,void*,const std::filesystem::path&cwd,STARTUPINFOW*,PROCESS_INFORMATION*info){try{return launch(split(line),cwd.string(),info);}catch(...){return false;}}
HMODULE LoadLibraryExW(const std::filesystem::path&p,HANDLE,DWORD){return dlopen(p.c_str(),RTLD_NOW|RTLD_LOCAL);}
void *GetProcAddress(HMODULE m,const char*n){return dlsym(m,n);}
BOOL FreeLibrary(HMODULE m){return dlclose(m)==0;}
HANDLE GetStdHandle(DWORD stream){return reinterpret_cast<HANDLE>(intptr_t(stream==STD_INPUT_HANDLE?-10:stream==STD_OUTPUT_HANDLE?-11:-12));}
static int descriptor(HANDLE h){auto n=intptr_t(h);return n==-10?0:n==-11?1:n==-12?2:resource(h)->fd;}
static std::atomic<bool> stdioCancelled=false;
void sfCancelStdio(){stdioCancelled=true;}
BOOL ReadFile(HANDLE h,void*b,DWORD n,DWORD*count,void*){if(descriptor(h)==STDIN_FILENO){pollfd input{STDIN_FILENO,POLLIN,0};while(!stdioCancelled){int ready=poll(&input,1,100);if(ready>0)break;if(ready<0&&errno!=EINTR){*count=0;return false;}}if(stdioCancelled){*count=0;return false;}}ssize_t r;do{r=read(descriptor(h),b,n);}while(r<0&&errno==EINTR);*count=r>0?r:0;return r>=0;}
BOOL WriteFile(HANDLE h,const void*b,DWORD n,DWORD*count,void*){ssize_t r;do{r=write(descriptor(h),b,n);}while(r<0&&errno==EINTR);*count=r>0?r:0;return r>=0;}
DWORD CharLowerBuffW(wchar_t*s,DWORD n){for(DWORD i=0;i<n;++i)s[i]=wchar_t(g_unichar_tolower(s[i]));return n;}
int FoldStringW(DWORD,const wchar_t*s,int n,wchar_t*out,int capacity){auto text=utf8(std::wstring(s,n));char*normal=g_utf8_normalize(text.data(),text.size(),G_NORMALIZE_NFD);if(!normal)return 0;auto result=wide(normal);g_free(normal);if(out){if(capacity<int(result.size()))return 0;std::copy(result.begin(),result.end(),out);}return result.size();}
int MultiByteToWideChar(UINT,DWORD,const char*s,int n,wchar_t*out,int cap){auto w=wide(std::string(s,n));if(out){if(cap<int(w.size()))return 0;std::copy(w.begin(),w.end(),out);}return w.size();}
int WideCharToMultiByte(UINT,DWORD,const wchar_t*s,int n,char*out,int cap,void*,void*){auto v=utf8(std::wstring(s,n));if(out){if(cap<int(v.size()))return 0;std::copy(v.begin(),v.end(),out);}return v.size();}
HINSTANCE ShellExecuteW(HWND,const wchar_t*,const wchar_t*url,const wchar_t*,const wchar_t*,int){return reinterpret_cast<HINSTANCE>(intptr_t(launch({"xdg-open",utf8(url)}, {},nullptr)?33:0));}
static BOOL fileDialog(OPENFILENAMEW*o,bool save){auto s=wide(dialog(save,false,save?"Save file":"Open file"));if(s.empty()||s.size()>=o->nMaxFile)return false;if(save&&o->lpstrDefExt&&!std::filesystem::path(utf8(s)).has_extension())s+=std::wstring(L".")+o->lpstrDefExt;if(s.size()>=o->nMaxFile)return false;wcscpy(o->lpstrFile,s.c_str());return true;}
BOOL GetOpenFileNameW(OPENFILENAMEW*o){return fileDialog(o,false);}
BOOL GetSaveFileNameW(OPENFILENAMEW*o){return fileDialog(o,true);}
namespace sf::platform { std::string chooseFolder(const std::string&title){return dialog(false,true,title);} }

void GetLocalTime(SYSTEMTIME *out){auto now=std::chrono::system_clock::now();auto value=std::chrono::system_clock::to_time_t(now);tm time{};localtime_r(&value,&time);*out={WORD(time.tm_year+1900),WORD(time.tm_mon+1),WORD(time.tm_wday),WORD(time.tm_mday),WORD(time.tm_hour),WORD(time.tm_min),WORD(time.tm_sec),WORD(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()%1000)};}

std::filesystem::path sfWidePath(const wchar_t *text){return std::filesystem::path(utf8(text));}

namespace sf::platform {
void configureVulkan() {
    setenv("DXVK_WSI_DRIVER","SDL2",0);
    if(const char *force=getenv("SF_FORCE_WARP");force&&*force&&strcmp(force,"0")) {
        for(const auto *folder:{"/usr/share/vulkan/icd.d","/etc/vulkan/icd.d"}) {
            std::error_code ignored;
            if(!std::filesystem::is_directory(folder,ignored))continue;
            for(const auto &file:std::filesystem::directory_iterator(folder)) {
                auto name=file.path().filename().string();
                if(name.starts_with("lvp_icd")&&file.path().extension()==".json") {
                    setenv("VK_DRIVER_FILES",file.path().c_str(),1);
                    setenv("VK_ICD_FILENAMES",file.path().c_str(),1);
                    return;
                }
            }
        }
        throw std::runtime_error("--warp requires the Mesa Vulkan software driver (mesa-vulkan-drivers)");
    }
}
}
