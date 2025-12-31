#pragma once

#include <cstdint>
#include <array>
#include <string>
#include <memory>

enum class ImageFormat : int {
    UNKNOWN = 0,
    GRAY = 1,
    RGB = 2,
    BGR = 3,
    RGBA = 4,
    BGRA = 5
};

class ImageView {
public:
    ImageView(void* data, int width, int height, int channels, ImageFormat format);
    ~ImageView();
    
    ImageView(const ImageView&) = delete;
    ImageView& operator=(const ImageView&) = delete;
    ImageView(ImageView&&) = default;
    ImageView& operator=(ImageView&&) = default;
    
    ImageView& resize(int width, int height);
    ImageView& resize_letterbox(int target_w, int target_h);
    ImageView& crop(int x, int y, int width, int height);
    ImageView& convert(ImageFormat format);
    ImageView& normalize(const std::array<float, 3>& mean,
                        const std::array<float, 3>& std);
    
    std::unique_ptr<class TensorView> to_tensor();
    std::unique_ptr<ImageView> clone() const;
    
    int width() const { return width_; }
    int height() const { return height_; }
    int channels() const { return channels_; }
    ImageFormat format() const { return format_; }
    void* data() const { return data_; }
    
private:
    void* data_;
    int width_;
    int height_;
    int channels_;
    ImageFormat format_;
};
