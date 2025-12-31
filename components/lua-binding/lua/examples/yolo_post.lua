-- 文件: post.lua
-- 描述: YOLO 检测模型后处理脚本

local sscma = require "sscma"

local CONFIG = {
    threshold = 0.5,
    iou_threshold = 0.45,
    labels = {"person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat", "traffic light"}
}

function run(tensor, builder)
    log.info("Postprocess: starting...")
    
    local shape = tensor.shape
    log.info("Postprocess: tensor shape = " .. shape[1] .. "x" .. shape[2] .. "x" .. shape[3] .. "x" .. shape[4])
    
    local data = tensor:data()
    
    log.info("Postprocess: decoding YOLO boxes...")
    local boxes = sscma.decode_yolo(tensor, 640, 640)
    log.info("Postprocess: detected " .. #boxes .. " raw boxes")
    
    log.info("Postprocess: running NMS with threshold " .. CONFIG.iou_threshold)
    local kept = sscma.nms(boxes, CONFIG.iou_threshold)
    log.info("Postprocess: " .. #kept .. " boxes after NMS")
    
    for _, idx in ipairs(kept) do
        local b = boxes[idx]
        if b.score >= CONFIG.threshold then
            local label = CONFIG.labels[b.class_id + 1] or "unknown"
            builder:add_box(b.x, b.y, b.x2 - b.x1, b.y2 - b.y1, b.score, b.class_id, label)
            log.info("Postprocess: detected " .. label .. " with score " .. string.format("%.2f", b.score))
        end
    end
    
    log.info("Postprocess: completed with " .. builder.count .. " results")
    return builder.count
end

function get_config()
    return CONFIG
end

return {
    run = run,
    get_config = get_config
}
