#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <mutex>

namespace calc {

// 日志级别
enum class LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR
};

// 日志系统单例
class Logger {
public:
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }
    
    // 禁用拷贝和赋值
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    // 设置日志级别
    void setLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        minLevel_ = level;
    }
    
    // 设置日志输出到文件
    void setOutputFile(const std::string& filename) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (fileStream_.is_open()) {
            fileStream_.close();
        }
        fileStream_.open(filename, std::ios::app);
        outputToFile_ = fileStream_.is_open();
    }
    
    // 启用/禁用控制台输出
    void setConsoleOutput(bool enable) {
        std::lock_guard<std::mutex> lock(mutex_);
        outputToConsole_ = enable;
    }
    
    // 日志输出方法
    void debug(const std::string& message) {
        log(LogLevel::DEBUG, message);
    }
    
    void info(const std::string& message) {
        log(LogLevel::INFO, message);
    }
    
    void warn(const std::string& message) {
        log(LogLevel::WARN, message);
    }
    
    void error(const std::string& message) {
        log(LogLevel::ERROR, message);
    }
    
    // 关闭日志系统
    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (fileStream_.is_open()) {
            fileStream_.close();
        }
    }
    
private:
    Logger() 
        : minLevel_(LogLevel::INFO)
        , outputToConsole_(true)
        , outputToFile_(false) {}
    
    ~Logger() {
        close();
    }
    
    void log(LogLevel level, const std::string& message) {
        if (level < minLevel_) {
            return;
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::string formattedMessage = formatMessage(level, message);
        
        if (outputToConsole_) {
            // 根据级别输出到不同的流
            if (level >= LogLevel::ERROR) {
                std::cerr << formattedMessage << std::endl;
            } else {
                std::cout << formattedMessage << std::endl;
            }
        }
        
        if (outputToFile_ && fileStream_.is_open()) {
            fileStream_ << formattedMessage << std::endl;
            fileStream_.flush();
        }
    }
    
    std::string formatMessage(LogLevel level, const std::string& message) {
        std::ostringstream oss;
        
        // 时间戳
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        oss << '.' << std::setfill('0') << std::setw(3) << ms.count();
        
        // 日志级别
        oss << " [" << levelToString(level) << "] ";
        
        // 消息内容
        oss << message;
        
        return oss.str();
    }
    
    std::string levelToString(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO:  return "INFO ";
            case LogLevel::WARN:  return "WARN ";
            case LogLevel::ERROR: return "ERROR";
            default: return "UNKNOWN";
        }
    }
    
    LogLevel minLevel_;
    bool outputToConsole_;
    bool outputToFile_;
    std::ofstream fileStream_;
    std::mutex mutex_;
};

// 便捷的全局日志宏
#define LOG_DEBUG(msg) calc::Logger::getInstance().debug(msg)
#define LOG_INFO(msg) calc::Logger::getInstance().info(msg)
#define LOG_WARN(msg) calc::Logger::getInstance().warn(msg)
#define LOG_ERROR(msg) calc::Logger::getInstance().error(msg)

} // namespace calc

#endif // LOGGER_H
