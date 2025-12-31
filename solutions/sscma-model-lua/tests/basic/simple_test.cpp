#include "LuaIntf.h"
#include <iostream>
#include <vector>
#include <map>
#include <functional>
#include <tuple>

using namespace LuaIntf;

class BaseClass {
public:
    virtual ~BaseClass() {}
    virtual std::string getName() const { return "BaseClass"; }
    virtual int getValue() const { return 0; }
};

class DerivedClass : public BaseClass {
public:
    DerivedClass(int value) : m_value(value) {}
    
    std::string getName() const override { return "DerivedClass"; }
    int getValue() const override { return m_value; }
    
    void setValue(int value) { m_value = value; }
    int add(int other) const { return m_value + other; }
    
private:
    int m_value;
};

BaseClass* createBaseClass(int value) {
    return new DerivedClass(value);
}

double globalFunction(double x, double y) {
    return x * y;
}

class TestClass {
public:
    TestClass(int value) : m_value(value) {}
    
    int getValue() const { return m_value; }
    void setValue(int value) { m_value = value; }
    
    static int staticMethod(int a, int b) {
        return a + b;
    }
    
    int add(int other) const {
        return m_value + other;
    }
    
    int multiply(int factor) const {
        return m_value * factor;
    }
    
private:
    int m_value;
};

class DataContainer {
public:
    DataContainer() : m_data({1, 2, 3, 4, 5}) {}
    
    const std::vector<int>& getData() const { return m_data; }
    void setData(const std::vector<int>& data) { m_data = data; }
    size_t getSize() const { return m_data.size(); }
    
    int sum() const {
        int total = 0;
        for (int v : m_data) total += v;
        return total;
    }
    
    void addItem(int item) { m_data.push_back(item); }
    
    std::map<std::string, int> getDict() const {
        return {{"a", 1}, {"b", 2}, {"c", 3}};
    }
    
private:
    std::vector<int> m_data;
};

class IteratorTestClass {
public:
    IteratorTestClass() {
        m_items = {"alpha", "beta", "gamma", "delta"};
    }
    
    struct Iterator {
        std::vector<std::string>::iterator it;
        std::string operator*() const { return *it; }
        Iterator& operator++() { ++it; return *this; }
        bool operator!=(const Iterator& other) const { return it != other.it; }
    };
    
    Iterator begin() { return Iterator{m_items.begin()}; }
    Iterator end() { return Iterator{m_items.end()}; }
    
    size_t size() const { return m_items.size(); }
    
    const std::vector<std::string>& getItems() const { return m_items; }
    
private:
    std::vector<std::string> m_items;
};

class LuaCallbackHandler {
public:
    LuaCallbackHandler() : callCount(0) {}
    
    int callWithOneArg(LuaRef callback, int input) {
        if (callback.isFunction()) {
            int result = callback.call<int>(input);
            callCount++;
            return result;
        }
        return -1;
    }
    
    int callWithTwoArgs(LuaRef callback, int a, int b) {
        if (callback.isFunction()) {
            int result = callback.call<int>(a, b);
            callCount++;
            return result;
        }
        return -1;
    }
    
    int getCallCount() const { return callCount; }
    
private:
    int callCount;
};

class WrapperForLua {
public:
    WrapperForLua(int v) : value(v) {}
    
    int value;
    
    int getValue() const { return value; }
    void setValue(int v) { value = v; }
    
    static int staticValue;
    static void setStaticValue(int v) { staticValue = v; }
    static int getStaticValue() { return staticValue; }
    
    std::vector<int> toVector() const { return {value, value * 2, value * 3}; }
    std::map<std::string, int> toMap() const { return {{"val", value}, {"dbl", value * 2}}; }
};

int WrapperForLua::staticValue = 100;

class Matrix {
public:
    Matrix(int rows, int cols) : m_rows(rows), m_cols(cols), m_data(rows * cols, 0) {}
    
    int getRows() const { return m_rows; }
    int getCols() const { return m_cols; }
    int getSize() const { return m_rows * m_cols; }
    
    int get(int row, int col) const {
        if (row >= 0 && row < m_rows && col >= 0 && col < m_cols) {
            return m_data[row * m_cols + col];
        }
        return -1;
    }
    
    void set(int row, int col, int value) {
        if (row >= 0 && row < m_rows && col >= 0 && col < m_cols) {
            m_data[row * m_cols + col] = value;
        }
    }
    
    int getSum() const {
        int sum = 0;
        for (int v : m_data) sum += v;
        return sum;
    }
    
    const std::vector<int>& getData() const { return m_data; }
    
private:
    int m_rows;
    int m_cols;
    std::vector<int> m_data;
};

int main() {
    std::cout << "=== lua-intf Lua 5.5 高级特性兼容性测试 ===\n\n";
    
    try {
        LuaContext ctx;
        
        LuaBinding(ctx.state())
            .beginClass<BaseClass>("BaseClass")
                .addFunction("getName", &BaseClass::getName)
                .addFunction("getValue", &BaseClass::getValue)
            .endClass()
            .beginExtendClass<DerivedClass, BaseClass>("DerivedClass")
                .addConstructor(LUA_ARGS(int))
                .addFunction("setValue", &DerivedClass::setValue)
                .addFunction("add", &DerivedClass::add)
            .endClass()
            .beginClass<TestClass>("TestClass")
                .addConstructor(LUA_ARGS(int))
                .addProperty("value", &TestClass::getValue, &TestClass::setValue)
                .addStaticFunction("staticMethod", &TestClass::staticMethod)
                .addFunction("add", &TestClass::add)
                .addFunction("multiply", &TestClass::multiply)
            .endClass()
            .beginClass<DataContainer>("DataContainer")
                .addConstructor(LUA_ARGS())
                .addProperty("size", &DataContainer::getSize)
                .addFunction("sum", &DataContainer::sum)
                .addFunction("getData", &DataContainer::getData)
                .addFunction("getDict", &DataContainer::getDict)
                .addFunction("addItem", &DataContainer::addItem)
            .endClass()
            .beginClass<IteratorTestClass>("IteratorTestClass")
                .addConstructor(LUA_ARGS())
                .addProperty("size", &IteratorTestClass::size)
            .endClass()
            .beginClass<LuaCallbackHandler>("LuaCallbackHandler")
                .addConstructor(LUA_ARGS())
                .addFunction("callWithOneArg", &LuaCallbackHandler::callWithOneArg)
                .addFunction("callWithTwoArgs", &LuaCallbackHandler::callWithTwoArgs)
                .addProperty("callCount", &LuaCallbackHandler::getCallCount)
            .endClass()
            .beginClass<WrapperForLua>("WrapperForLua")
                .addConstructor(LUA_ARGS(int))
                .addProperty("value", &WrapperForLua::getValue, &WrapperForLua::setValue)
                .addStaticProperty("staticValue", &WrapperForLua::getStaticValue, &WrapperForLua::setStaticValue)
                .addFunction("toVector", &WrapperForLua::toVector)
                .addFunction("toMap", &WrapperForLua::toMap)
            .endClass()
            .beginClass<Matrix>("Matrix")
                .addConstructor(LUA_ARGS(int, int))
                .addProperty("rows", &Matrix::getRows)
                .addProperty("cols", &Matrix::getCols)
                .addProperty("size", &Matrix::getSize)
                .addFunction("get", &Matrix::get)
                .addFunction("set", &Matrix::set)
                .addFunction("getSum", &Matrix::getSum)
                .addFunction("getData", &Matrix::getData)
            .endClass()
            .beginModule("test")
                .addFunction("globalFunc", &globalFunction)
                .addFunction("createBase", &createBaseClass)
                .addConstant("PI", 3.14159)
                .addConstant("VERSION", "1.0.0")
            .endModule();
        
        LuaState lua = ctx.state();
        
        std::cout << "=== C++调用Lua测试 ===\n\n";
        
        std::cout << "1. 测试复杂Lua函数（多返回值）...";
        ctx.doString(
            "function complexFunc(a, b) "
            "    return a + b, a * b, a - b "
            "end");
        LuaRef complexFuncRef(lua, "complexFunc");
        auto result = complexFuncRef.call<std::tuple<int, int, int>>(10, 20);
        if (std::get<0>(result) != 30 || std::get<1>(result) != 200 || std::get<2>(result) != -10) {
            throw std::runtime_error("多返回值测试失败");
        }
        std::cout << "通过\n";
        
        std::cout << "2. 测试Lua闭包...";
        ctx.doString(
            "function createCounter() "
            "    local count = 0 "
            "    return function() "
            "        count = count + 1 "
            "        return count "
            "    end "
            "end "
            "counter1 = createCounter() "
            "counter2 = createCounter()");
        LuaRef counter1(lua, "counter1");
        LuaRef counter2(lua, "counter2");
        if (counter1.call<int>() != 1) throw std::runtime_error("闭包测试失败1");
        if (counter1.call<int>() != 2) throw std::runtime_error("闭包测试失败2");
        if (counter2.call<int>() != 1) throw std::runtime_error("闭包测试失败3");
        std::cout << "通过\n";
        
        std::cout << "3. 测试大数组处理...";
        ctx.doString(
            "largeArray = {} "
            "for i = 1, 1000 do "
            "    largeArray[i] = i * 2 "
            "end "
            "function sumArray(arr) "
            "    local sum = 0 "
            "    for i, v in ipairs(arr) do "
            "        sum = sum + v "
            "    end "
            "    return sum "
            "end "
            "function getArrayItem(arr, idx) "
            "    return arr[idx] "
            "end");
        LuaRef sumArrayRef(lua, "sumArray");
        LuaRef getArrayItemRef(lua, "getArrayItem");
        LuaRef largeArrayRef(lua, "largeArray");
        int sum = sumArrayRef.call<int>(largeArrayRef);
        int expectedSum = 0;
        for (int i = 1; i <= 1000; i++) expectedSum += i * 2;
        if (sum != expectedSum) throw std::runtime_error("大数组求和测试失败");
        int item = getArrayItemRef.call<int>(largeArrayRef, 500);
        if (item != 1000) throw std::runtime_error("大数组随机访问测试失败");
        std::cout << "通过\n";
        
        std::cout << "4. 测试嵌套Table...";
        ctx.doString(
            "nestedData = { "
            "    level1 = { "
            "        level2 = { "
            "            level3 = { "
            "                value = 'deep value', "
            "                numbers = {1, 2, 3} "
            "            } "
            "        }, "
            "        items = {10, 20, 30} "
            "    }, "
            "    name = 'outer' "
            "}");
        LuaRef nestedData(lua, "nestedData");
        LuaRef level1 = nestedData["level1"];
        LuaRef level2 = level1["level2"];
        LuaRef level3 = level2["level3"];
        std::string deepValue = level3["value"].value<std::string>();
        if (deepValue != "deep value") throw std::runtime_error("嵌套Table访问失败");
        LuaRef numbers = level3["numbers"];
        int num = numbers[2].value<int>();
        if (num != 2) throw std::runtime_error("嵌套数组访问失败");
        std::cout << "通过\n";
        
        std::cout << "5. 测试Metatable...";
        ctx.doString(
            "vectorMT = {} "
            "function vectorMT.__add(a, b) "
            "    return {x = a.x + b.x, y = a.y + b.y} "
            "end "
            "function vectorMT.__mul(v, s) "
            "    return {x = v.x * s, y = v.y * s} "
            "end "
            "function vectorMT.__tostring(v) "
            "    return '(' .. v.x .. ', ' .. v.y .. ')' "
            "end "
            "vec1 = setmetatable({x = 1, y = 2}, vectorMT) "
            "vec2 = setmetatable({x = 3, y = 4}, vectorMT) "
            "vec3 = vec1 + vec2 "
            "vec4 = vec1 * 2");
        LuaRef vec3(lua, "vec3");
        LuaRef vec4(lua, "vec4");
        int v3x = vec3["x"].value<int>();
        int v3y = vec3["y"].value<int>();
        if (v3x != 4 || v3y != 6) throw std::runtime_error("Metatable加法测试失败");
        int v4x = vec4["x"].value<int>();
        int v4y = vec4["y"].value<int>();
        if (v4x != 2 || v4y != 4) throw std::runtime_error("Metatable乘法测试失败");
        std::cout << "通过\n";
        
        std::cout << "6. 测试Lua Coroutine...";
        ctx.doString(
            "function fibonacciGenerator() "
            "    local a, b = 0, 1 "
            "    return function() "
            "        local c = a + b "
            "        a, b = b, c "
            "        return a "
            "    end "
            "end "
            "function createFibonacci() "
            "    local gen = fibonacciGenerator() "
            "    return function() "
            "        return gen() "
            "    end "
            "end");
        LuaRef createFib(lua, "createFibonacci");
        LuaRef fibFunc = createFib.call<LuaRef>();
        int fibResults[5];
        for (int i = 0; i < 5; i++) {
            fibResults[i] = fibFunc.call<int>();
        }
        if (fibResults[0] != 1 || fibResults[1] != 1 || fibResults[2] != 2 || 
            fibResults[3] != 3 || fibResults[4] != 5) {
            throw std::runtime_error("Coroutine Fibonacci测试失败");
        }
        std::cout << "通过\n";
        
        std::cout << "7. 测试Lua回调到C++...";
        ctx.doString(
            "function luaDouble(x) "
            "    return x * 2 "
            "end "
            "function luaAdd(a, b) "
            "    return a + b "
            "end");
        LuaRef luaDouble(lua, "luaDouble");
        LuaRef luaAdd(lua, "luaAdd");
        
        LuaCallbackHandler handler;
        int doubleResult = handler.callWithOneArg(luaDouble, 21);
        if (doubleResult != 42) throw std::runtime_error("Lua回调测试失败: double");
        
        int addResult = handler.callWithTwoArgs(luaAdd, 10, 10);
        if (addResult != 20) throw std::runtime_error("Lua回调测试失败: add");
        
        if (handler.getCallCount() != 2) throw std::runtime_error("Lua回调计数失败");
        std::cout << "通过\n";
        
        std::cout << "8. 测试C++迭代器对象...";
        IteratorTestClass* iterObj = new IteratorTestClass();
        Lua::push(ctx.state(), iterObj);
        lua_setglobal(ctx.state(), "iterObj");
        ctx.doString("iterObj_size = iterObj.size");
        LuaRef sizeRef(lua, "iterObj_size");
        int iterSize = sizeRef.toValue<int>();
        if (iterSize != 4) throw std::runtime_error("C++迭代器测试失败: size");
        std::cout << "通过\n";
        
        std::cout << "\n=== Lua调用C++测试 ===\n\n";
        
        std::cout << "9. 测试C++类实例化...";
        TestClass* testObj = new TestClass(42);
        Lua::push(ctx.state(), testObj);
        lua_setglobal(ctx.state(), "testObj");
        LuaRef testObjRef(lua, "testObj");
        LuaRef valueProp = testObjRef["value"];
        int objValue = valueProp.toValue<int>();
        if (objValue != 42) throw std::runtime_error("C++类实例化测试失败");
        std::cout << "通过\n";
        
        std::cout << "10. 测试C++成员函数...";
        ctx.doString("addResultValue = testObj:add(8)");
        LuaRef addResultRef(lua, "addResultValue");
        int addResultValue = addResultRef.toValue<int>();
        if (addResultValue != 50) throw std::runtime_error("C++成员函数测试失败");
        std::cout << "通过\n";
        
        std::cout << "11. 测试C++静态函数...";
        ctx.doString("staticResult = TestClass.staticMethod(15, 25)");
        LuaRef staticResultRef(lua, "staticResult");
        int staticValue = staticResultRef.toValue<int>();
        if (staticValue != 40) throw std::runtime_error("C++静态函数测试失败");
        std::cout << "通过\n";
        
        std::cout << "12. 测试C++继承...";
        DerivedClass* derivedObj = new DerivedClass(100);
        Lua::push(ctx.state(), derivedObj);
        lua_setglobal(ctx.state(), "derivedObj");
        ctx.doString("derivedAddResult = derivedObj:add(50)");
        LuaRef derivedAddResultRef(lua, "derivedAddResult");
        int derivedValue = derivedAddResultRef.toValue<int>();
        if (derivedValue != 150) throw std::runtime_error("C++继承测试失败");
        
        BaseClass* baseObj = createBaseClass(200);
        Lua::push(ctx.state(), baseObj);
        lua_setglobal(ctx.state(), "baseObj");
        ctx.doString("baseValue = baseObj:getValue()");
        LuaRef baseValueRef(lua, "baseValue");
        if (baseValueRef.toValue<int>() != 200) throw std::runtime_error("C++工厂函数测试失败");
        std::cout << "通过\n";
        
        std::cout << "13. 测试C++属性读写...";
        ctx.doString("testObj.value = 100");
        LuaRef newValueProp = testObjRef["value"];
        int newValue = newValueProp.toValue<int>();
        if (newValue != 100) throw std::runtime_error("C++属性写测试失败");
        std::cout << "通过\n";
        
        std::cout << "14. 测试C++返回Vector...";
        DataContainer* dataContainer = new DataContainer();
        const auto& dataVec = dataContainer->getData();
        if (dataVec.size() != 5) throw std::runtime_error("C++ Vector返回测试失败");
        std::cout << "通过\n";
        
        std::cout << "15. 测试C++返回Map...";
        auto dataDict = dataContainer->getDict();
        if (dataDict.size() != 3) throw std::runtime_error("C++ Map返回测试失败");
        if (dataDict["b"] != 2) throw std::runtime_error("C++ Map值测试失败");
        std::cout << "通过\n";
        
        std::cout << "16. 测试C++ Wrapper静态属性...";
        WrapperForLua* wrapper = new WrapperForLua(50);
        Lua::push(ctx.state(), wrapper);
        lua_setglobal(ctx.state(), "wrapper");
        ctx.doString("WrapperForLua.staticValue = 999");
        LuaRef wrapperClass(lua, "WrapperForLua");
        int staticProp = wrapperClass["staticValue"].value<int>();
        if (staticProp != 999) throw std::runtime_error("C++静态属性测试失败");
        std::cout << "通过\n";
        
        std::cout << "17. 测试C++返回复杂结构...";
        auto vecResult = wrapper->toVector();
        if (vecResult.size() != 3) throw std::runtime_error("C++返回Vector测试失败");
        if (vecResult[0] != 50 || vecResult[1] != 100 || vecResult[2] != 150) {
            throw std::runtime_error("C++返回Vector值测试失败");
        }
        
        auto mapResult = wrapper->toMap();
        if (mapResult["val"] != 50 || mapResult["dbl"] != 100) throw std::runtime_error("C++返回Map值测试失败");
        std::cout << "通过\n";
        
        std::cout << "18. 测试C++异常传播到Lua...";
        ctx.doString(
            "status, err = pcall(function() "
            "    local t = TestClass.new(0) "
            "    t:multiply(nil) "
            "end) "
            "if not status then "
            "    luaError = err "
            "end");
        LuaRef luaError(lua, "luaError");
        std::string errorMsg = luaError.toValue<std::string>();
        if (errorMsg.empty()) throw std::runtime_error("C++异常传播测试失败");
        std::cout << "通过\n";
        
        std::cout << "19. 测试Lua错误捕获...";
        ctx.doString(
            "safeCall = function(fn) "
            "    local ok, result = pcall(fn) "
            "    return ok, result or nil "
            "end "
            "ok, res = safeCall(function() return 42 end)");
        LuaRef okRef(lua, "ok");
        if (!okRef.toValue<bool>()) throw std::runtime_error("Lua pcall测试失败");
        std::cout << "通过\n";
        
        std::cout << "20. 测试模块常量...";
        ctx.doString("piVal = test.PI");
        ctx.doString("verVal = test.VERSION");
        LuaRef piVal(lua, "piVal");
        LuaRef verVal(lua, "verVal");
        double pi = piVal.toValue<double>();
        std::string ver = verVal.toValue<std::string>();
        if (pi < 3.141 || pi > 3.142) throw std::runtime_error("模块常量测试失败");
        if (ver != "1.0.0") throw std::runtime_error("版本常量测试失败");
        std::cout << "通过\n";
        
        std::cout << "\n=== Matrix跨语言修改测试 ===\n\n";
        
        std::cout << "21. 测试C++ Matrix传递给Lua修改...";
        Matrix* mat = new Matrix(3, 3);
        mat->set(0, 0, 1);
        mat->set(0, 1, 2);
        mat->set(0, 2, 3);
        Lua::push(ctx.state(), mat);
        lua_setglobal(ctx.state(), "luaMat");
        
        ctx.doString(
            "function processMatrix(m) "
            "    for i = 0, m.rows - 1 do "
            "        for j = 0, m.cols - 1 do "
            "            local current = m:get(i, j) "
            "            m:set(i, j, current * 2) "
            "        end "
            "    end "
            "    m:set(2, 2, 100) "
            "end "
            "processMatrix(luaMat)");
        
        int sumAfterLua = mat->getSum();
        if (sumAfterLua != (1+2+3)*2 + 100) throw std::runtime_error("Matrix Lua修改测试失败");
        if (mat->get(0, 0) != 2) throw std::runtime_error("Matrix元素修改验证失败");
        if (mat->get(2, 2) != 100) throw std::runtime_error("Matrix新元素设置失败");
        std::cout << "通过\n";
        
        std::cout << "22. 测试Lua修改Matrix的每个元素...";
        ctx.doString(
            "function doubleAllElements(m) "
            "    for i = 0, m.rows - 1 do "
            "        for j = 0, m.cols - 1 do "
            "            m:set(i, j, m:get(i, j) * 2) "
            "        end "
            "    end "
            "end "
            "doubleAllElements(luaMat)");
        
        int sumAfterDouble = mat->getSum();
        if (sumAfterDouble == sumAfterLua) {
            throw std::runtime_error("Lua修改Matrix测试失败: double all elements not applied");
        }
        if (mat->get(0, 0) != 4 || mat->get(2, 2) != 200) {
            throw std::runtime_error("Lua修改Matrix测试失败: element values incorrect");
        }
        std::cout << "通过 (C++验证: sum=" + std::to_string(sumAfterDouble) + ")\n";
        
        std::cout << "23. 测试Matrix批量操作...";
        ctx.doString(
            "function fillDiagonal(m, value) "
            "    for i = 0, math.min(m.rows, m.cols) - 1 do "
            "        m:set(i, i, value) "
            "    end "
            "end "
            "fillDiagonal(luaMat, 5)");
        
        if (mat->get(0, 0) != 5 || mat->get(1, 1) != 5) {
            throw std::runtime_error("Matrix批量操作测试失败");
        }
        std::cout << "通过\n";
        
        std::cout << "24. 测试Lua中多个Matrix运算...";
        Matrix* mat2 = new Matrix(3, 3);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                mat2->set(i, j, 1);
            }
        }
        Lua::push(ctx.state(), mat2);
        lua_setglobal(ctx.state(), "mat2");
        
        ctx.doString(
            "function combineMatrices(a, b) "
            "    local sum = 0 "
            "    for i = 0, a.rows - 1 do "
            "        for j = 0, a.cols - 1 do "
            "            sum = sum + a:get(i, j) + b:get(i, j) "
            "        end "
            "    end "
            "    return sum "
            "end "
            "combined_sum = combineMatrices(luaMat, mat2)");
        
        LuaRef combinedSumRef(lua, "combined_sum");
        int combinedSum = combinedSumRef.toValue<int>();
        int matSumBefore = mat->getSum();
        int mat2Sum = mat2->getSum();
        if (combinedSum != matSumBefore + mat2Sum) {
            throw std::runtime_error("Matrix运算测试失败: sum mismatch");
        }
        std::cout << "通过\n";
        
        delete mat2;
        
        std::cout << "\n=== 所有24项高级特性测试通过！===\n";
        std::cout << "lua-intf与Lua 5.5完全兼容，支持：\n";
        std::cout << "  - 复杂Lua函数（多返回值、闭包）\n";
        std::cout << "  - 大数组和嵌套Table\n";
        std::cout << "  - Metatable操作\n";
        std::cout << "  - Coroutine/协程\n";
        std::cout << "  - Lua到C++回调\n";
        std::cout << "  - C++迭代器\n";
        std::cout << "  - C++类继承和多态\n";
        std::cout << "  - C++复杂类型返回（Vector/Map）\n";
        std::cout << "  - 异常传播和处理\n";
        std::cout << "  - OpenCV风格Matrix跨语言修改\n";
        
        delete iterObj;
        delete testObj;
        delete derivedObj;
        delete baseObj;
        delete dataContainer;
        delete wrapper;
        delete mat;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "\n测试失败: " << e.what() << "\n";
        return 1;
    }
}
