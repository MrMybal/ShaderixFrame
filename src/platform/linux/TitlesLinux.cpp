#include "render/Titles.h"
#include <pango/pangocairo.h>

namespace sf {
void TitleRasterizer::retain(const Project &project) {
    std::erase_if(cache, [&](const auto &entry) {
        auto *clip = project.findClip(entry.first);
        return !clip || !clip->title.enabled;
    });
}
const Image &TitleRasterizer::at(const Clip &clip, double time, unsigned width, unsigned height,
                                 int projectHeight) {
    if (!clip.title.enabled || !width || !height || projectHeight <= 0)
        throw std::runtime_error("Invalid title dimensions");
    float size = std::clamp(clip.param("font_size", time, 48), 4.f, 1024.f) * height / projectHeight;
    float red = std::clamp(clip.param("text_r", time, 1), 0.f, 1.f);
    float green = std::clamp(clip.param("text_g", time, 1), 0.f, 1.f);
    float blue = std::clamp(clip.param("text_b", time, 1), 0.f, 1.f);
    float alpha = std::clamp(clip.param("text_a", time, 1), 0.f, 1.f);
    float outline = std::clamp(clip.param("text_outline", time, 0), 0.f, 16.f) * height / projectHeight;
    float shadow = std::clamp(clip.param("text_shadow", time, 0), 0.f, 1.f);
    float shadowX = clip.param("text_shadow_x", time, 4) * height / projectHeight;
    float shadowY = clip.param("text_shadow_y", time, 4) * height / projectHeight;
    float blur = std::clamp(clip.param("text_shadow_blur", time, 0), 0.f, 32.f) * height / projectHeight;
    // Box behind the text: opacity, colour and padding around the text's own bounds.
    float box = std::clamp(clip.param("text_box", time, 0), 0.f, 1.f);
    float boxRed = std::clamp(clip.param("text_box_r", time, 0), 0.f, 1.f);
    float boxGreen = std::clamp(clip.param("text_box_g", time, 0), 0.f, 1.f);
    float boxBlue = std::clamp(clip.param("text_box_b", time, 0), 0.f, 1.f);
    float padding = std::clamp(clip.param("text_box_padding", time, 12), 0.f, 200.f) * height / projectHeight;
    // Shadow and outline colours (black by default), and the share of the text already written.
    float shadowRed = std::clamp(clip.param("text_shadow_r", time, 0), 0.f, 1.f);
    float shadowGreen = std::clamp(clip.param("text_shadow_g", time, 0), 0.f, 1.f);
    float shadowBlue = std::clamp(clip.param("text_shadow_b", time, 0), 0.f, 1.f);
    float outlineRed = std::clamp(clip.param("text_outline_r", time, 0), 0.f, 1.f);
    float outlineGreen = std::clamp(clip.param("text_outline_g", time, 0), 0.f, 1.f);
    float outlineBlue = std::clamp(clip.param("text_outline_b", time, 0), 0.f, 1.f);
    auto text = sx::Widen(clip.title.text);
    auto written = UINT32(std::lround(std::clamp(clip.param("text_reveal", time, 1), 0.f, 1.f) * text.size()));
    Json key = Json::Array();
    for (auto value :
         {Json(clip.title.text), Json(clip.title.font), Json(clip.title.alignment), Json(clip.title.bold),
          Json(clip.title.italic), Json(width), Json(height), Json(size), Json(red), Json(green), Json(blue),
          Json(alpha), Json(outline), Json(shadow), Json(shadowX), Json(shadowY), Json(blur), Json(box),
          Json(boxRed), Json(boxGreen), Json(boxBlue), Json(padding), Json(shadowRed), Json(shadowGreen),
          Json(shadowBlue), Json(outlineRed), Json(outlineGreen), Json(outlineBlue), Json(written)})
        key.Push(value);
    auto signature = key.Dump(0);
    auto &cached = cache[clip.id];
    if (cached.signature == signature)
        return cached.image;
    auto *surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,width,height);
    auto *drawing=cairo_create(surface);
    auto *layout=pango_cairo_create_layout(drawing);
    auto *font=pango_font_description_new();
    pango_font_description_set_family(font,clip.title.font.empty()?"sans-serif":clip.title.font.c_str());
    pango_font_description_set_absolute_size(font,size*PANGO_SCALE);
    pango_font_description_set_weight(font,clip.title.bold?PANGO_WEIGHT_BOLD:PANGO_WEIGHT_NORMAL);
    pango_font_description_set_style(font,clip.title.italic?PANGO_STYLE_ITALIC:PANGO_STYLE_NORMAL);
    pango_layout_set_font_description(layout,font);
    pango_layout_set_text(layout,clip.title.text.c_str(),clip.title.text.size());
    pango_layout_set_width(layout,int(width*.9f*PANGO_SCALE));
    pango_layout_set_wrap(layout,PANGO_WRAP_WORD_CHAR);
    pango_layout_set_alignment(layout,clip.title.alignment==0?PANGO_ALIGN_LEFT:clip.title.alignment==2?PANGO_ALIGN_RIGHT:PANGO_ALIGN_CENTER);
    auto *attributes=pango_attr_list_new();
    if(written<text.size()) {
        auto *hide=pango_attr_foreground_alpha_new(0);
        hide->start_index=sx::Narrow(text.substr(0,written)).size();hide->end_index=G_MAXUINT;
        auto *color=pango_attr_foreground_new(0,0,0);
        color->start_index=hide->start_index;color->end_index=hide->end_index;
        pango_attr_list_insert(attributes,color);
        pango_attr_list_insert(attributes,hide);
        pango_layout_set_attributes(layout,attributes);
    }
    PangoRectangle ink{},logical{};pango_layout_get_pixel_extents(layout,&ink,&logical);
    double x=width*.05,y=(double(height)-logical.height)*.5;
    if(box>0){cairo_set_source_rgba(drawing,boxRed,boxGreen,boxBlue,box*alpha);cairo_rectangle(drawing,x+ink.x-padding,y+ink.y-padding,ink.width+2*padding,ink.height+2*padding);cairo_fill(drawing);}
    auto paint=[&](double dx,double dy,float r,float g,float b,float a){cairo_set_source_rgba(drawing,r,g,b,a);cairo_move_to(drawing,x+dx,y+dy);pango_cairo_show_layout(drawing,layout);};
    if(shadow>0){paint(shadowX,shadowY,shadowRed,shadowGreen,shadowBlue,shadow*alpha);if(blur>0)for(int ring=1;ring<=2;++ring)for(int n=0;n<12;++n){float a=n*6.2831853f/12;paint(shadowX+std::cos(a)*blur*ring/2,shadowY+std::sin(a)*blur*ring/2,shadowRed,shadowGreen,shadowBlue,shadow*alpha/12);}}
    if(outline>0)for(int n=0;n<24;++n){float a=n*6.2831853f/24;paint(std::cos(a)*outline,std::sin(a)*outline,outlineRed,outlineGreen,outlineBlue,alpha);}
    paint(0,0,red,green,blue,alpha);
    cairo_surface_flush(surface);
    Image result;result.width=width;result.height=height;result.pixels.resize(size_t(width)*height*4);
    auto *pixels=cairo_image_surface_get_data(surface);int stride=cairo_image_surface_get_stride(surface);
    for(unsigned row=0;row<height;++row)memcpy(result.pixels.data()+size_t(row)*width*4,pixels+size_t(row)*stride,width*4);
    auto status=cairo_status(drawing);auto surfaceStatus=cairo_surface_status(surface);
    pango_attr_list_unref(attributes);pango_font_description_free(font);g_object_unref(layout);cairo_destroy(drawing);cairo_surface_destroy(surface);
    if(status!=CAIRO_STATUS_SUCCESS||surfaceStatus!=CAIRO_STATUS_SUCCESS)throw std::runtime_error("Pango/Cairo title rendering failed");
    for(size_t i=0;i<result.pixels.size();i+=4){unsigned a=result.pixels[i+3];for(int channel=0;channel<3;++channel)result.pixels[i+channel]=a?BYTE(std::min(255u,(unsigned(result.pixels[i+channel])*255+a/2)/a)):0;}
    cached.image=std::move(result);cached.signature=std::move(signature);return cached.image;
}
} // namespace sf
