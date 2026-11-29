#pragma once
#include <regex>
#include <set>
#include <string>

namespace sf::platform {
// Shaderixel's pinned emitter groups stateless helpers into SXH methods. Native
// vkd3d accepts the equivalent global functions, with a host-owned name prefix.
inline std::string portableGraphHlsl(const std::string &source) {
    std::smatch match;
    if(!std::regex_search(source,match,std::regex(R"(\bstruct\s+SXH\s*\{)")))return source;
    size_t begin=size_t(match.position()),body=begin+size_t(match.length()),end=body;
    unsigned depth=1;
    while(end<source.size()&&depth){if(source[end]=='{')++depth;else if(source[end]=='}')--depth;++end;}
    if(depth||end>=source.size()||source[end]!=';')return source;
    std::string helpers=source.substr(body,end-body-1),tail=source.substr(end+1);
    std::set<std::string> names;
    const std::regex function(R"(\b(?:float[1-4]?|int[1-4]?|uint[1-4]?|bool[1-4]?)\s+([A-Za-z_][A-Za-z_0-9]*)\s*\()");
    for(auto i=std::sregex_iterator(helpers.begin(),helpers.end(),function);i!=std::sregex_iterator();++i)names.insert((*i)[1]);
    for(const auto &name:names){
        helpers=std::regex_replace(helpers,std::regex("\\b"+name+R"(\s*\()"),"sf_sxh_"+name+"(");
        tail=std::regex_replace(tail,std::regex(R"(\bsxh\s*\.\s*)"+name+R"(\s*\()"),"sf_sxh_"+name+"(");
    }
    tail=std::regex_replace(tail,std::regex(R"(\bSXH\s+sxh\s*;)"),"");
    return source.substr(0,begin)+helpers+tail;
}
}
