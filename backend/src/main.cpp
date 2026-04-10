#include "calculator.h"
#include "logger.h"
#include <iostream>
#include <string>
#include <cstring>
#include <filesystem>

void printUsage(const char* programName) {
    std::cout << "用法：" << std::endl;
    std::cout << "  " << programName << "                     # 交互式模式" << std::endl;
    std::cout << "  " << programName << " <filename>          # 从文件读取批处理" << std::endl;
    std::cout << "  " << programName << " -e <expression>     # 计算单个表达式" << std::endl;
    std::cout << "  " << programName << " --log-level <level> # 设置日志级别 (DEBUG/INFO/WARN/ERROR)" << std::endl;
    std::cout << "  " << programName << " --log-file <file>   # 输出日志到文件" << std::endl;
    std::cout << "  " << programName << " -h / --help         # 显示帮助" << std::endl;
    std::cout << "\n示例：" << std::endl;
    std::cout << "  " << programName << " -e \"3 + 5 * 2\"" << std::endl;
    std::cout << "  " << programName << " input.txt" << std::endl;
    std::cout << "  " << programName << " --log-level DEBUG --log-file calc.log" << std::endl;
}

int main(int argc, char* argv[]) {
    calc::Calculator calculator;
    
    // 默认日志配置：INFO 级别，只输出到控制台
    calc::Logger& logger = calc::Logger::getInstance();
    logger.setLevel(calc::LogLevel::INFO);
    logger.setConsoleOutput(false);  // 默认关闭日志到控制台（避免干扰用户输出）
    
    // 启用错误日志到临时文件，用于问题定位（跨平台）
    {
        std::string logPath;
        try {
            logPath = (std::filesystem::temp_directory_path() / "calculator_error.log").string();
        } catch (...) {
            logPath = "calculator_error.log";  // 兜底：当前工作目录
        }
        logger.setOutputFile(logPath);
    }
    
    try {
        // 解析命令行参数
        int i = 1;
        std::string expression;
        std::string filename;
        bool expressionMode = false;
        
        while (i < argc) {
            std::string arg = argv[i];
            
            // 日志级别
            if (arg == "--log-level" && i + 1 < argc) {
                std::string level = argv[i + 1];
                if (level == "DEBUG") {
                    logger.setLevel(calc::LogLevel::DEBUG);
                    logger.setConsoleOutput(true);
                } else if (level == "INFO") {
                    logger.setLevel(calc::LogLevel::INFO);
                    logger.setConsoleOutput(true);
                } else if (level == "WARN") {
                    logger.setLevel(calc::LogLevel::WARN);
                    logger.setConsoleOutput(true);
                } else if (level == "ERROR") {
                    logger.setLevel(calc::LogLevel::ERROR);
                    logger.setConsoleOutput(true);
                }
                i += 2;
                continue;
            }
            
            // 日志文件
            if (arg == "--log-file" && i + 1 < argc) {
                logger.setOutputFile(argv[i + 1]);
                i += 2;
                continue;
            }
            
            // 帮助信息
            if (arg == "-h" || arg == "--help") {
                printUsage(argv[0]);
                return 0;
            }
            
            // 单表达式模式
            if (arg == "-e" && i + 1 < argc) {
                expression = argv[i + 1];
                expressionMode = true;
                i += 2;
                continue;
            }
            
            // 文件名
            if (filename.empty() && arg[0] != '-') {
                filename = arg;
            }
            
            i++;
        }
        
        LOG_INFO("计算器程序启动");
        
        // 单表达式模式
        if (expressionMode) {
            std::cout << "表达式: " << expression << std::endl;
            double result = calculator.evaluate(expression);
            std::cout << "结果: " << result << std::endl;
            LOG_INFO("表达式计算完成");
            return 0;
        }
        
        // 文件批处理模式
        if (!filename.empty()) {
            calculator.evaluateFile(filename);
            LOG_INFO("文件批处理完成");
            return 0;
        }
        
        // 交互式模式
        calculator.interactiveMode();
        LOG_INFO("交互式模式退出");
        
    } catch (const calc::CalculatorException& e) {
        LOG_ERROR(std::string("计算器异常: ") + e.what());
        std::cerr << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("系统异常: ") + e.what());
        std::cerr << "错误：" << e.what() << std::endl;
        return 1;
    }
    
    logger.close();
    return 0;
}
