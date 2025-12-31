function run(tensor, result_ptr)
    print("Postprocess: processing tensor")

    local count = sscma.get_result_count(result_ptr)
    print("Current result count: " .. tostring(count))

    sscma.add_box(result_ptr, 10.0, 20.0, 100.0, 80.0, 0.95, 0, "test")
    print("Postprocess: added bbox")

    return 0
end
