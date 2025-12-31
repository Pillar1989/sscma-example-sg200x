#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

enum class DataType : int {
    UINT8 = 0,
    INT8 = 1,
    UINT16 = 2,
    INT16 = 3,
    UINT32 = 4,
    INT32 = 5,
    FLOAT32 = 6,
    FLOAT64 = 7
};

class TensorView {
public:
    TensorView(void* data, const std::array<int, 4>& shape, DataType dtype);
    ~TensorView();
    
    TensorView(const TensorView&) = delete;
    TensorView& operator=(const TensorView&) = delete;
    TensorView(TensorView&&) = default;
    TensorView& operator=(TensorView&&) = default;
    
    void* data() const { return data_; }
    const auto& shape() const { return shape_; }
    int dims() const { return dims_; }
    DataType dtype() const { return dtype_; }
    size_t size() const { return size_; }
    int elem_count() const;
    
    std::unique_ptr<TensorView> clone() const;
    
    template<typename T>
    T* cast_data() { return static_cast<T*>(data_); }
    
    template<typename T>
    const T* cast_data() const { return static_cast<T*>(data_); }
    
    static const char* get_ffi_typedef();
    
private:
    void* data_;
    std::array<int, 4> shape_;
    int dims_;
    DataType dtype_;
    size_t size_;
};
