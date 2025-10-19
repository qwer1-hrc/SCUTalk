#include <iostream>
#include <boost/asio.hpp>
#include <string>
#include <functional>
#include <Python.h>
#include "Session.h"
#include "Server.h"

using boost::asio::ip::tcp;
using namespace std;

int main() {
    try {
        boost::asio::io_context io_context;
        
        Server server(io_context, 10086);
        
        std::cout << "服务器启动在端口10086，等待连接..." << std::endl;
        io_context.run();
    }
    catch (std::exception& e) {
        std::cerr << "异常: " << e.what() << std::endl;
    }

    std::cout << "服务器关闭" << std::endl;
    system("pause");
    return 0;
}

/*
int main() {
    Py_Initialize();
    // 检查初始化是否成功
    if (!Py_IsInitialized()) {
        std::cerr << "Python解释器初始化失败" << std::endl;
        return 1;
    }
    PyRun_SimpleString("import openai");
    PyRun_SimpleString("sys.path.append('e://python project//')");
    // 导入Python模块
    PyObject* pModule = PyImport_ImportModule("1");  // 不需要.py后缀
    if (!pModule) {
        std::cerr << "模块导入失败" << std::endl;
        Py_Finalize();
        return 1;
    }

    // 获取模块中的函数
    PyObject* pFunc = PyObject_GetAttrString(pModule, "test");
    if (!pFunc || !PyCallable_Check(pFunc)) {
        std::cerr << "无法找到函数" << std::endl;
        Py_XDECREF(pFunc);
        Py_DECREF(pModule);
        Py_Finalize();
        return 1;
    }

    // 创建参数
    PyObject* pArgs = PyTuple_Pack(1, PyLong_FromLong(42));

    // 调用Python函数
    PyObject* pResult = PyObject_CallObject(pFunc, pArgs);

    // 处理返回值
    if (pResult) {
        long result = PyLong_AsLong(pResult);
        std::cout << "结果: " << result << std::endl;
        Py_DECREF(pResult);
    }

    // 清理资源
    Py_DECREF(pArgs);
    Py_DECREF(pFunc);
    Py_DECREF(pModule);

    // 终止Python解释器
    Py_Finalize();

    return 0;
}
*/