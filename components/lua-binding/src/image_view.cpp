#include "image_view.h"
#include "tensor_view.h"
#include <cstring>
#include <algorithm>
#include <cmath>

ImageView::ImageView(void* data, int width, int height, int channels, ImageFormat format)
    : data_(data), width_(width), height_(height), channels_(channels), format_(format) {}

ImageView::~ImageView() = default;

ImageView& ImageView::resize(int target_w, int target_h) {
    if (!data_ || target_w <= 0 || target_h <= 0) {
        return *this;
    }
    
    int src_w = width_;
    int src_h = height_;
    int c = channels_;
    
    size_t src_stride = src_w * c;
    size_t dst_stride = target_w * c;
    size_t src_size = src_stride * src_h;
    size_t dst_size = dst_stride * target_h;
    
    uint8_t* new_data = new uint8_t[dst_size];
    float scale_x = static_cast<float>(src_w) / target_w;
    float scale_y = static_cast<float>(src_h) / target_h;
    
    for (int y = 0; y < target_h; ++y) {
        int src_y = static_cast<int>(y * scale_y);
        src_y = std::min(src_y, src_h - 1);
        
        for (int x = 0; x < target_w; ++x) {
            int src_x = static_cast<int>(x * scale_x);
            src_x = std::min(src_x, src_w - 1);
            
            for (int ch = 0; ch < c; ++ch) {
                new_data[y * dst_stride + x * c + ch] = 
                    static_cast<uint8_t*>(
                        data_)[src_y * src_stride + src_x * c + ch];
            }
        }
    }
    
    delete[] static_cast<uint8_t*>(data_);
    data_ = new_data;
    width_ = target_w;
    height_ = target_h;
    
    return *this;
}

ImageView& ImageView::resize_letterbox(int target_w, int target_h) {
    if (!data_ || target_w <= 0 || target_h <= 0) {
        return *this;
    }
    
    int src_w = width_;
    int src_h = height_;
    int c = channels_;
    
    float scale = std::min(static_cast<float>(target_w) / src_w,
                          static_cast<float>(target_h) / src_h);
    
    int new_w = static_cast<int>(src_w * scale);
    int new_h = static_cast<int>(src_h * scale);
    
    size_t new_stride = new_w * c;
    size_t target_stride = target_w * c;
    size_t new_size = new_stride * new_h;
    size_t target_size = target_stride * target_h;
    
    uint8_t* scaled_data = new uint8_t[new_size];
    
    for (int y = 0; y < new_h; ++y) {
        for (int x = 0; x < new_w; ++x) {
            int src_x = static_cast<int>(x / scale);
            int src_y = static_cast<int>(y / scale);
            
            for (int ch = 0; ch < c; ++ch) {
                scaled_data[y * new_stride + x * c + ch] = 
                    static_cast<uint8_t*>(
                        data_)[src_y * src_w * c + src_x * c + ch];
            }
        }
    }
    
    uint8_t* padded_data = new uint8_t[target_size];
    std::memset(padded_data, 114, target_size);
    
    int offset_x = (target_w - new_w) / 2;
    int offset_y = (target_h - new_h) / 2;
    
    for (int y = 0; y < new_h; ++y) {
        std::memcpy(padded_data + (offset_y + y) * target_stride + offset_x * c,
                    scaled_data + y * new_stride,
                    new_stride);
    }
    
    delete[] scaled_data;
    delete[] static_cast<uint8_t*>(data_);
    
    data_ = padded_data;
    width_ = target_w;
    height_ = target_h;
    
    return *this;
}

ImageView& ImageView::crop(int x, int y, int w, int h) {
    if (!data_ || x < 0 || y < 0 || w <= 0 || h <= 0) {
        return *this;
    }
    
    if (x + w > width_ || y + h > height_) {
        return *this;
    }
    
    int c = channels_;
    size_t src_stride = width_ * c;
    size_t dst_stride = w * c;
    size_t dst_size = dst_stride * h;
    
    uint8_t* new_data = new uint8_t[dst_size];
    
    for (int row = 0; row < h; ++row) {
        std::memcpy(new_data + row * dst_stride,
                    static_cast<uint8_t*>(data_) + (y + row) * src_stride + x * c,
                    dst_stride);
    }
    
    delete[] static_cast<uint8_t*>(data_);
    data_ = new_data;
    width_ = w;
    height_ = h;
    
    return *this;
}

ImageView& ImageView::convert(ImageFormat target_format) {
    if (!data_ || format_ == target_format) {
        return *this;
    }
    
    int w = width_;
    int h = height_;
    int c = channels_;
    size_t size = w * h * c;
    
    uint8_t* new_data = new uint8_t[size];
    
    auto src_rgb = [this](int idx) -> std::tuple<uint8_t, uint8_t, uint8_t> {
        uint8_t* d = static_cast<uint8_t*>(data_);
        return {d[idx], d[idx + 1], d[idx + 2]};
    };
    
    if (format_ == ImageFormat::RGB && target_format == ImageFormat::BGR) {
        for (int i = 0; i < w * h; ++i) {
            new_data[i * 3] = static_cast<uint8_t*>(data_)[i * 3 + 2];
            new_data[i * 3 + 1] = static_cast<uint8_t*>(data_)[i * 3 + 1];
            new_data[i * 3 + 2] = static_cast<uint8_t*>(data_)[i * 3];
        }
    } else if (format_ == ImageFormat::BGR && target_format == ImageFormat::RGB) {
        for (int i = 0; i < w * h; ++i) {
            new_data[i * 3] = static_cast<uint8_t*>(data_)[i * 3 + 2];
            new_data[i * 3 + 1] = static_cast<uint8_t*>(data_)[i * 3 + 1];
            new_data[i * 3 + 2] = static_cast<uint8_t*>(data_)[i * 3];
        }
    } else if (format_ == ImageFormat::RGB && target_format == ImageFormat::GRAY) {
        for (int i = 0; i < w * h; ++i) {
            float r = static_cast<uint8_t*>(data_)[i * 3];
            float g = static_cast<uint8_t*>(data_)[i * 3 + 1];
            float b = static_cast<uint8_t*>(data_)[i * 3 + 2];
            new_data[i] = static_cast<uint8_t>(0.299f * r + 0.587f * g + 0.114f * b);
        }
        channels_ = 1;
    } else {
        std::memcpy(new_data, data_, size);
    }
    
    delete[] static_cast<uint8_t*>(data_);
    data_ = new_data;
    format_ = target_format;
    
    return *this;
}

ImageView& ImageView::normalize(const std::array<float, 3>& mean,
                                const std::array<float, 3>& std) {
    if (!data_ || channels_ != 3) {
        return *this;
    }
    
    int w = width_;
    int h = height_;
    
    for (int i = 0; i < w * h; ++i) {
        for (int c = 0; c < 3; ++c) {
            float value = static_cast<uint8_t*>(data_)[i * 3 + c];
            value = (value - mean[c]) / std[c];
            static_cast<uint8_t*>(data_)[i * 3 + c] = 
                static_cast<uint8_t>(std::max(0.0f, std::min(255.0f, value)));
        }
    }
    
    return *this;
}

std::unique_ptr<TensorView> ImageView::to_tensor() {
    if (!data_) {
        return nullptr;
    }
    
    int w = width_;
    int h = height_;
    int c = channels_;
    
    std::array<int, 4> shape = {1, c, h, w};
    size_t float_size = sizeof(float) * c * h * w;
    float* tensor_data = new float[float_size / sizeof(float)];
    
    for (int i = 0; i < c * h * w; ++i) {
        tensor_data[i] = static_cast<uint8_t*>(data_)[i] / 255.0f;
    }
    
    return std::make_unique<TensorView>(tensor_data, shape, DataType::FLOAT32);
}

std::unique_ptr<ImageView> ImageView::clone() const {
    if (!data_) {
        return nullptr;
    }
    
    size_t size = width_ * height_ * channels_;
    uint8_t* new_data = new uint8_t[size];
    std::memcpy(new_data, data_, size);
    
    return std::make_unique<ImageView>(new_data, width_, height_, channels_, format_);
}
