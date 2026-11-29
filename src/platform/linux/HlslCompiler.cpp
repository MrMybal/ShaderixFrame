// DXVK Native uses the System V ABI. vkd3d-utils' D3DCompile/COM entry points
// use the Windows ABI even in an ELF library. Use vkd3d-shader's native C API
// and return a host-owned blob, so the two COM conventions never cross.
#include <d3dcompiler.h>
#include "GraphHlsl.h"
#include <vkd3d_shader.h>
#include <atomic>
#include <cstring>
#include <vector>
#include <new>
#include <cstdlib>
#include <cstdio>
namespace {
class Blob final : public ID3DBlob {
    std::atomic<ULONG> references{1};
    std::vector<unsigned char> data;
public:
    Blob(const void *source,size_t bytes):data(bytes){if(bytes)memcpy(data.data(),source,bytes);}
    HRESULT QueryInterface(REFIID id,void **out) override {
        if(!out)return E_POINTER;
        if(id==__uuidof(IUnknown)||id==__uuidof(ID3DBlob)){*out=this;AddRef();return S_OK;}
        *out=nullptr;return E_NOINTERFACE;
    }
    ULONG AddRef() override{return ++references;}
    ULONG Release() override{auto count=--references;if(!count)delete this;return count;}
    void *GetBufferPointer() override{return data.data();}
    SIZE_T GetBufferSize() override{return data.size();}
};
int rejectInclude(const char*,bool,const char*,void*,vkd3d_shader_code*) {return VKD3D_ERROR_INVALID_ARGUMENT;}
void closeInclude(const vkd3d_shader_code*,void*) {}
}
HRESULT D3DCompile(const void *source,SIZE_T bytes,const char *name,const D3D_SHADER_MACRO *defines,
                  ID3DInclude *include,const char *entry,const char *profile,UINT flags,UINT,
                  ID3DBlob **output,ID3DBlob **errors){
    if(output)*output=nullptr;if(errors)*errors=nullptr;
    if(!source||!profile||!output||include)return E_INVALIDARG;
    vkd3d_shader_code code{};char *messages=nullptr;
    try {
        auto portable=sf::platform::portableGraphHlsl(std::string(static_cast<const char*>(source),bytes));
        std::vector<vkd3d_shader_macro> macros;
        if(defines)for(auto *define=defines;define->Name;++define)macros.push_back({define->Name,define->Definition});
        vkd3d_shader_preprocess_info preprocess{};
        preprocess.type=VKD3D_SHADER_STRUCTURE_TYPE_PREPROCESS_INFO;preprocess.macros=macros.data();preprocess.macro_count=macros.size();
        preprocess.pfn_open_include=rejectInclude;preprocess.pfn_close_include=closeInclude;
        vkd3d_shader_hlsl_source_info hlsl{};
        hlsl.type=VKD3D_SHADER_STRUCTURE_TYPE_HLSL_SOURCE_INFO;hlsl.next=&preprocess;hlsl.entry_point=entry;hlsl.profile=profile;
        vkd3d_shader_compile_option options[]={{VKD3D_SHADER_COMPILE_OPTION_API_VERSION,VKD3D_SHADER_API_VERSION_2_2},
            {VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_ORDER,flags&D3DCOMPILE_PACK_MATRIX_ROW_MAJOR?VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_ROW_MAJOR:VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_COLUMN_MAJOR}};
        vkd3d_shader_compile_info info{};info.type=VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO;info.next=&hlsl;info.source={portable.data(),portable.size()};
        info.source_type=VKD3D_SHADER_SOURCE_HLSL;info.target_type=VKD3D_SHADER_TARGET_DXBC_TPF;info.source_name=name;
        info.log_level=VKD3D_SHADER_LOG_WARNING;info.options=options;info.option_count=2;
        int result=vkd3d_shader_compile(&info,&code,&messages);
        if(result<0&&std::getenv("SF_DUMP_FAILED_HLSL")) {
            std::fwrite(source,1,bytes,stderr);
            std::fputs("\n--- END FAILED HLSL ---\n",stderr);
        }
        if(messages&&errors)*errors=new Blob(messages,strlen(messages)+1);
        if(result>=0)*output=new Blob(code.code,code.size);
        vkd3d_shader_free_messages(messages);vkd3d_shader_free_shader_code(&code);
        return result>=0?S_OK:E_FAIL;
    }catch(const std::bad_alloc&){vkd3d_shader_free_messages(messages);vkd3d_shader_free_shader_code(&code);return E_OUTOFMEMORY;}
}
