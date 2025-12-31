#include "tensor_view.h"
#include <cstring>

static const size_t DATA_TYPE_SIZES[] = {
    1, 1, 2, 2, 4, 4, 4, 8
};

TensorView::TensorView(void* data, const std::array<int, 4>& shape, DataType dtype)
    : data_(data), shape_(shape), dtype_(dtype) {
    dims_ = 0;
    size_ = 1;
    
    for (int i = 0; i < 4; ++i) {
        if (shape_[i] > 0) {
            dims_ = i + 1;
            size_ *= shape_[i];
        }
    }
    
    size_ *= DATA_TYPE_SIZES[static_cast<int>(dtype)];
}

TensorView::~TensorView() {
    delete[] static_cast<uint8_t*>(data_);
}

int TensorView::elem_count() const {
    int count = 1;
    for (int i = 0; i < dims_; ++i) {
        count *= shape_[i];
    }
    return count;
}

std::unique_ptr<TensorView> TensorView::clone() const {
    size_t data_size = size_;
    uint8_t* new_data = new uint8_t[data_size];
    memcpy(new_data, data_, data_size);
    
    auto result = std::make_unique<TensorView>(new_data, shape_, dtype_);
    return result;
}

const char* TensorView::get_ffi_typedef() {
    return "typedef struct { void* data; int shape[4]; int dims; int dtype; } TensorView;";
}
