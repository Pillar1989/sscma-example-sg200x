-- 文件: preprocess.lua
-- 描述: YOLO 检测模型预处理脚本

local img = require "img"

local CONFIG = {
    input_width = 640,
    input_height = 640,
    input_format = "RGB",
    letterbox = true,
    mean = {0, 0, 0},
    std = {1, 1, 1}
}

function run(input_image)
    log.info("Preprocess: starting...")
    
    if CONFIG.letterbox then
        input_image:resize_letterbox(CONFIG.input_width, CONFIG.input_height)
    else
        input_image:resize(CONFIG.input_width, CONFIG.input_height)
    end
    
    input_image:convert(CONFIG.input_format)
    input_image:normalize(CONFIG.mean, CONFIG.std)
    
    local tensor = input_image:to_tensor()
    
    log.info("Preprocess: tensor shape = " .. tensor.shape[1] .. "x" .. tensor.shape[2] .. "x" .. tensor.shape[3])
    
    return tensor
end

function get_config()
    return CONFIG
end

return {
    run = run,
    get_config = get_config
}
