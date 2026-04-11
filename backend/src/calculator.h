#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <string>
#include <vector>
#include <stack>
#include <unordered_map>
#include <stdexcept>
#include <memory>

namespace calc {

// Token 类型枚举
enum class TokenType {
    NUMBER,         // 数字（整数、小数）
    VARIABLE,       // 变量
    FUNCTION,       // 数学函数
    OPERATOR,       // 运算符（包括赋值 =）
    LPAREN,         // 左括号
    RPAREN,         // 右括号
    END             // 结束符
};

// Token 结构体
struct Token {
    TokenType type;
    std::string value;
    double numValue;  // 用于存储数字值
    
    Token(TokenType t = TokenType::END, const std::string& v = "", double n = 0.0)
        : type(t), value(v), numValue(n) {}
};

// 运算符信息
struct OperatorInfo {
    int precedence;        // 优先级
    bool rightAssociative; // 是否右结合
    bool isUnary;          // 是否一元运算符
    
    OperatorInfo(int p = 0, bool r = false, bool u = false)
        : precedence(p), rightAssociative(r), isUnary(u) {}
};

// 词法分析器
class Tokenizer {
public:
    explicit Tokenizer(const std::string& input);
    std::vector<Token> tokenize();
    
private:
    std::string input_;
    size_t pos_;
    
    void skipWhitespace();
    bool isAtEnd() const;
    char peek() const;
    char peekNext() const;
    char advance();
    bool match(char expected);
    
    Token number();
    Token identifier();
    Token operatorToken();
};

// 表达式解析器
class ExpressionParser {
public:
    explicit ExpressionParser(const std::vector<Token>& tokens);
    std::vector<Token> toPostfix();  // 转换为后缀表达式（RPN）
    
private:
    std::vector<Token> tokens_;
    std::unordered_map<std::string, OperatorInfo> operators_;
    
    void initOperators();
    int getPrecedence(const std::string& op) const;
    bool isRightAssociative(const std::string& op) const;
    bool isOperator(const std::string& op) const;
};

// 符号表（变量管理）
class SymbolTable {
public:
    SymbolTable();
    void set(const std::string& name, double value);
    double get(const std::string& name) const;
    bool exists(const std::string& name) const;
    void clear();
    void printAll() const;
    
private:
    std::unordered_map<std::string, double> symbols_;
};

// 计算器主类
class Calculator {
public:
    Calculator();
    
    // 计算表达式
    double evaluate(const std::string& expression);
    
    // 从文件读取并批量计算
    void evaluateFile(const std::string& filename);
    
    // 交互式模式
    void interactiveMode();
    
    // 获取符号表
    SymbolTable& getSymbolTable() { return symbolTable_; }
    
private:
    SymbolTable symbolTable_;
    
    // 保留字检查
    bool isReserved(const std::string& name) const;
    
    // 使用后缀表达式计算结果
    double evaluatePostfix(const std::vector<Token>& postfix);
    
    // 执行运算
    double performOperation(const std::string& op, double left, double right);
    double performUnaryOperation(const std::string& op, double operand);
};

// 异常类
class CalculatorException : public std::runtime_error {
public:
    explicit CalculatorException(const std::string& message)
        : std::runtime_error(message) {}
};

class DivisionByZeroException : public CalculatorException {
public:
    DivisionByZeroException()
        : CalculatorException("错误：除零异常") {}
};

class UndefinedVariableException : public CalculatorException {
public:
    explicit UndefinedVariableException(const std::string& varName)
        : CalculatorException("错误：未定义的变量 '" + varName + "'") {}
};

class SyntaxErrorException : public CalculatorException {
public:
    explicit SyntaxErrorException(const std::string& message)
        : CalculatorException("语法错误：" + message) {}
};

} // namespace calc

#endif // CALCULATOR_H
