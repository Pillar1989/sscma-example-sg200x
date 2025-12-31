#include "image_view.h"
#include "tensor_view.h"
#include <memory>
#include <cstring>
#include <iostream>
#include "LuaIntf.h"

static ImageView* img_new(lua_State* L, int w, int h, int c) {
    return new ImageView(nullptr, w, h, c, ImageFormat::RGB);
}

static int img_get_width(ImageView* img) {
    return img->width();
}

static int img_get_height(ImageView* img) {
    return img->height();
}

static int img_get_channels(ImageView* img) {
    return img->channels();
}

static ImageView* img_resize(ImageView* img, int w, int h) {
    auto* result = new ImageView(img->data(), img->width(), img->height(), img->channels(), img->format());
    result->resize(w, h);
    return result;
}

static ImageView* img_resize_letterbox(ImageView* img, int w, int h) {
    auto* result = new ImageView(img->data(), img->width(), img->height(), img->channels(), img->format());
    result->resize_letterbox(w, h);
    return result;
}

static ImageView* img_crop(ImageView* img, int x, int y, int w, int h) {
    auto* result = new ImageView(img->data(), img->width(), img->height(), img->channels(), img->format());
    result->crop(x, y, w, h);
    return result;
}

static ImageView* img_convert(ImageView* img, const char* fmt) {
    ImageFormat format = (strcmp(fmt, "RGB") == 0) ? ImageFormat::RGB :
                        (strcmp(fmt, "BGR") == 0) ? ImageFormat::BGR :
                        (strcmp(fmt, "GRAY") == 0) ? ImageFormat::GRAY : ImageFormat::UNKNOWN;
    auto* result = new ImageView(img->data(), img->width(), img->height(), img->channels(), img->format());
    result->convert(format);
    return result;
}

static ImageView* img_normalize(ImageView* img, double mean, double std) {
    auto* result = new ImageView(img->data(), img->width(), img->height(), img->channels(), img->format());
    result->normalize({(float)mean, (float)mean, (float)mean}, {(float)std, (float)std, (float)std});
    return result;
}

static TensorView* img_to_tensor(ImageView* img) {
    auto tensor = img->to_tensor();
    TensorView* result = tensor.release();
    return result;
}

static void img_delete(ImageView* img) {
    delete img;
}

static void tensor_delete(TensorView* tensor) {
    delete tensor;
}

int luaopen_img(lua_State* L) {
    LuaIntf::LuaBinding(L)
        .beginModule("img")
            .addFunction("new", &img_new)
        .endModule()
        .beginClass<ImageView>("ImageView")
            .addProperty("width", &img_get_width)
            .addProperty("height", &img_get_height)
            .addProperty("channels", &img_get_channels)
            .addFunction("resize", &img_resize)
            .addFunction("resize_letterbox", &img_resize_letterbox)
            .addFunction("crop", &img_crop)
            .addFunction("convert", &img_convert)
            .addFunction("normalize", &img_normalize)
            .addFunction("to_tensor", &img_to_tensor)
            .addFunction("__gc", &img_delete)
        .endClass()
        .beginClass<TensorView>("TensorView")
            .addFunction("__gc", &tensor_delete)
        .endClass();
    return 1;
}
