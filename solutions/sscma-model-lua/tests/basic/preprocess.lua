function run(image)
    print("Preprocess: handling image " .. tostring(image))
    print("Image width: " .. tostring(image.width))
    print("Image height: " .. tostring(image.height))

    local tensor = image:to_tensor()
    print("Preprocess: created tensor")

    return tensor
end
