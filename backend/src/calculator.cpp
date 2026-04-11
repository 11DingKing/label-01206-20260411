#include "calculator.h"
#include "logger.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <algorithm>

namespace calc {

// ============================================================================
// Tokenizer 实现
// ============================================================================

Tokenizer::Tokenizer(const std::string& input)
    : input_(input), pos_(0) {}

std::vector<Token> Tokenizer::tokenize() {
    LOG_DEBUG("开始词法分析: " + input_);
    std::vector<Token> tokens;
    
    while (!isAtEnd()) {
        skipWhitespace();
        if (isAtEnd()) break;
        
        char c = peek();
        
        // 数字
        if (std::isdigit(c) || (c == '.' && std::isdigit(peekNext()))) {
            tokens.push_back(number());
        }
        // 变量或关键字
        else if (std::isalpha(c) || c == '_') {
            tokens.push_back(identifier());
        }
        // 运算符
        else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
                 c == '^' || c == '(' || c == ')' || c == '=' ||
                 c == '>' || c == '<' || c == '!' || c == '&' || c == '|') {
            tokens.push_back(operatorToken());
        }
        else {
            std::string error = std::string("非法字符 '") + c + "'";
            LOG_ERROR(error);
            throw SyntaxErrorException(error);
        }
    }
    
    tokens.push_back(Token(TokenType::END));
    LOG_DEBUG("词法分析完成，生成 " + std::to_string(tokens.size()) + " 个 Token");
    return tokens;
}

void Tokenizer::skipWhitespace() {
    while (!isAtEnd() && std::isspace(peek())) {
        advance();
    }
}

bool Tokenizer::isAtEnd() const {
    return pos_ >= input_.length();
}

char Tokenizer::peek() const {
    if (isAtEnd()) return '\0';
    return input_[pos_];
}

char Tokenizer::peekNext() const {
    if (pos_ + 1 >= input_.length()) return '\0';
    return input_[pos_ + 1];
}

char Tokenizer::advance() {
    return input_[pos_++];
}

bool Tokenizer::match(char expected) {
    if (isAtEnd()) return false;
    if (peek() != expected) return false;
    advance();
    return true;
}

Token Tokenizer::number() {
    std::string numStr;
    
    // 读取整数部分
    while (!isAtEnd() && std::isdigit(peek())) {
        numStr += advance();
    }
    
    // 读取小数部分
    if (!isAtEnd() && peek() == '.') {
        numStr += advance();
        while (!isAtEnd() && std::isdigit(peek())) {
            numStr += advance();
        }
    }
    
    // 读取科学计数法
    if (!isAtEnd() && (peek() == 'e' || peek() == 'E')) {
        numStr += advance();
        if (!isAtEnd() && (peek() == '+' || peek() == '-')) {
            numStr += advance();
        }
        while (!isAtEnd() && std::isdigit(peek())) {
            numStr += advance();
        }
    }
    
    double value = std::stod(numStr);
    return Token(TokenType::NUMBER, numStr, value);
}

bool isFunctionName(const std::string& name) {
    static const std::vector<std::string> functions = {
        "sqrt", "abs", "sin", "cos", "log", "floor", "ceil"
    };
    for (const auto& f : functions) {
        if (name == f) return true;
    }
    return false;
}

Token Tokenizer::identifier() {
    std::string id;
    
    while (!isAtEnd() && (std::isalnum(peek()) || peek() == '_')) {
        id += advance();
    }
    
    size_t savedPos = pos_;
    skipWhitespace();
    bool followedByParen = !isAtEnd() && peek() == '(';
    pos_ = savedPos;
    
    if (isFunctionName(id) && followedByParen) {
        return Token(TokenType::FUNCTION, id);
    }
    
    return Token(TokenType::VARIABLE, id);
}

Token Tokenizer::operatorToken() {
    char c = advance();
    
    if (c == '(') return Token(TokenType::LPAREN, "(");
    if (c == ')') return Token(TokenType::RPAREN, ")");
    
    // 处理双字符运算符
    if (c == '=' && match('=')) return Token(TokenType::OPERATOR, "==");
    if (c == '!' && match('=')) return Token(TokenType::OPERATOR, "!=");
    if (c == '>' && match('=')) return Token(TokenType::OPERATOR, ">=");
    if (c == '<' && match('=')) return Token(TokenType::OPERATOR, "<=");
    if (c == '&' && match('&')) return Token(TokenType::OPERATOR, "&&");
    if (c == '|' && match('|')) return Token(TokenType::OPERATOR, "||");
    
    // 单字符 & 和 | 不是合法运算符，前置报错
    if (c == '&') {
        std::string error = "非法运算符 '&'，是否想使用逻辑与 '&&'？";
        LOG_ERROR(error);
        throw SyntaxErrorException(error);
    }
    if (c == '|') {
        std::string error = "非法运算符 '|'，是否想使用逻辑或 '||'？";
        LOG_ERROR(error);
        throw SyntaxErrorException(error);
    }
    
    // 单字符运算符
    if (c == '=') return Token(TokenType::OPERATOR, "=");
    
    std::string op(1, c);
    return Token(TokenType::OPERATOR, op);
}

// ============================================================================
// ExpressionParser 实现 (Shunting Yard Algorithm)
// ============================================================================

ExpressionParser::ExpressionParser(const std::vector<Token>& tokens)
    : tokens_(tokens) {
    initOperators();
}

void ExpressionParser::initOperators() {
    // 优先级从低到高
    operators_["="]  = OperatorInfo(0, true, false);   // 赋值：最低优先级，右结合
    operators_["||"] = OperatorInfo(1, false, false);
    operators_["&&"] = OperatorInfo(2, false, false);
    operators_["=="] = OperatorInfo(3, false, false);
    operators_["!="] = OperatorInfo(3, false, false);
    operators_[">"]  = OperatorInfo(4, false, false);
    operators_["<"]  = OperatorInfo(4, false, false);
    operators_[">="] = OperatorInfo(4, false, false);
    operators_["<="] = OperatorInfo(4, false, false);
    operators_["+"]  = OperatorInfo(5, false, false);
    operators_["-"]  = OperatorInfo(5, false, false);
    operators_["*"]  = OperatorInfo(6, false, false);
    operators_["/"]  = OperatorInfo(6, false, false);
    operators_["%"]  = OperatorInfo(6, false, false);
    operators_["^"]  = OperatorInfo(7, true, false);   // 幂运算右结合
    operators_["!"]  = OperatorInfo(8, true, true);    // 一元逻辑非
    operators_["u-"] = OperatorInfo(8, true, true);    // 一元负号
    operators_["u+"] = OperatorInfo(8, true, true);    // 一元正号
}

int ExpressionParser::getPrecedence(const std::string& op) const {
    auto it = operators_.find(op);
    return (it != operators_.end()) ? it->second.precedence : -1;
}

bool ExpressionParser::isRightAssociative(const std::string& op) const {
    auto it = operators_.find(op);
    return (it != operators_.end()) ? it->second.rightAssociative : false;
}

bool ExpressionParser::isOperator(const std::string& op) const {
    return operators_.find(op) != operators_.end();
}

std::vector<Token> ExpressionParser::toPostfix() {
    std::vector<Token> output;
    std::stack<Token> operatorStack;
    
    bool expectOperand = true;
    
    for (size_t i = 0; i < tokens_.size(); ++i) {
        const Token& token = tokens_[i];
        
        switch (token.type) {
            case TokenType::NUMBER:
                output.push_back(token);
                expectOperand = false;
                break;
                
            case TokenType::VARIABLE:
                output.push_back(token);
                expectOperand = false;
                break;
                
            case TokenType::FUNCTION:
                operatorStack.push(token);
                expectOperand = true;
                break;
                
            case TokenType::OPERATOR: {
                std::string op = token.value;
                
                if (expectOperand) {
                    if (op == "-") op = "u-";
                    else if (op == "+") op = "u+";
                    else if (op == "!") {
                    }
                }
                
                while (!operatorStack.empty() &&
                       operatorStack.top().type != TokenType::LPAREN &&
                       operatorStack.top().type != TokenType::FUNCTION) {
                    std::string topOp = operatorStack.top().value;
                    int topPrec = getPrecedence(topOp);
                    int curPrec = getPrecedence(op);
                    
                    if ((topPrec > curPrec) ||
                        (topPrec == curPrec && !isRightAssociative(op))) {
                        output.push_back(operatorStack.top());
                        operatorStack.pop();
                    } else {
                        break;
                    }
                }
                
                operatorStack.push(Token(TokenType::OPERATOR, op));
                expectOperand = true;
                break;
            }
                
            case TokenType::LPAREN:
                operatorStack.push(token);
                expectOperand = true;
                break;
                
            case TokenType::RPAREN:
                while (!operatorStack.empty() &&
                       operatorStack.top().type != TokenType::LPAREN) {
                    output.push_back(operatorStack.top());
                    operatorStack.pop();
                }
                
                if (operatorStack.empty()) {
                    throw SyntaxErrorException("括号不匹配：缺少左括号");
                }
                
                operatorStack.pop();
                
                if (!operatorStack.empty() && operatorStack.top().type == TokenType::FUNCTION) {
                    output.push_back(operatorStack.top());
                    operatorStack.pop();
                }
                
                expectOperand = false;
                break;
                
            case TokenType::END:
                break;
                
            default:
                throw SyntaxErrorException("意外的 token 类型");
        }
    }
    
    while (!operatorStack.empty()) {
        if (operatorStack.top().type == TokenType::LPAREN) {
            throw SyntaxErrorException("括号不匹配：缺少右括号");
        }
        output.push_back(operatorStack.top());
        operatorStack.pop();
    }
    
    return output;
}

// ============================================================================
// SymbolTable 实现
// ============================================================================

SymbolTable::SymbolTable() {
    // 内置数学常量
    symbols_["PI"] = 3.14159265358979323846;      // 圆周率
    symbols_["E"]  = 2.71828182845904523536;      // 自然常数
    symbols_["SQRT2"] = 1.41421356237309504880;   // 根号2
    symbols_["SQRT3"] = 1.73205080756887729352;   // 根号3
    symbols_["PHI"] = 1.61803398874989484820;     // 黄金分割比
    symbols_["SQRT5"] = 2.23606797749978969640;   // 根号5
    symbols_["LN2"] = 0.69314718055994530941;     // ln(2)
    symbols_["LN10"] = 2.30258509299404568401;    // ln(10)
}

void SymbolTable::set(const std::string& name, double value) {
    symbols_[name] = value;
}

double SymbolTable::get(const std::string& name) const {
    auto it = symbols_.find(name);
    if (it == symbols_.end()) {
        throw UndefinedVariableException(name);
    }
    return it->second;
}

bool SymbolTable::exists(const std::string& name) const {
    return symbols_.find(name) != symbols_.end();
}

void SymbolTable::clear() {
    symbols_.clear();
    // 恢复内置常量
    symbols_["PI"] = 3.14159265358979323846;
    symbols_["E"]  = 2.71828182845904523536;
    symbols_["SQRT2"] = 1.41421356237309504880;
    symbols_["SQRT3"] = 1.73205080756887729352;
    symbols_["PHI"] = 1.61803398874989484820;
    symbols_["SQRT5"] = 2.23606797749978969640;
    symbols_["LN2"] = 0.69314718055994530941;
    symbols_["LN10"] = 2.30258509299404568401;
}

void SymbolTable::printAll() const {
    if (symbols_.empty()) {
        std::cout << "  (符号表为空)" << std::endl;
        return;
    }
    
    std::cout << "  当前变量：" << std::endl;
    for (const auto& pair : symbols_) {
        std::cout << "    " << pair.first << " = " << pair.second << std::endl;
    }
}

// ============================================================================
// Calculator 实现
// ============================================================================

Calculator::Calculator() {}

double Calculator::evaluate(const std::string& expression) {
    LOG_INFO("开始计算表达式: " + expression);
    
    // 空表达式检查
    if (expression.empty()) {
        LOG_WARN("表达式为空");
        throw SyntaxErrorException("表达式为空");
    }
    
    // 词法分析
    Tokenizer tokenizer(expression);
    std::vector<Token> tokens = tokenizer.tokenize();
    
    // 移除末尾的 END token
    if (!tokens.empty() && tokens.back().type == TokenType::END) {
        tokens.pop_back();
    }
    
    if (tokens.empty()) {
        throw SyntaxErrorException("表达式为空");
    }
    
    // 转换为后缀表达式
    ExpressionParser parser(tokens);
    std::vector<Token> postfix = parser.toPostfix();
    
    // 计算后缀表达式
    return evaluatePostfix(postfix);
}

bool Calculator::isReserved(const std::string& name) const {
    static const std::vector<std::string> reserved = {
        "PI", "E", "SQRT2", "SQRT3", "PHI", "SQRT5", "LN2", "LN10",
        "if", "else", "while", "for", "return", "function"
    };
    for (const auto& r : reserved) {
        if (name == r) return true;
    }
    return false;
}

double performFunction(const std::string& funcName, double arg) {
    LOG_DEBUG("执行函数: " + funcName + "(" + std::to_string(arg) + ")");
    
    if (funcName == "sqrt") {
        if (arg < 0) {
            LOG_ERROR("sqrt 参数为负数: " + std::to_string(arg));
            throw CalculatorException("sqrt 函数参数不能为负数");
        }
        return std::sqrt(arg);
    }
    if (funcName == "abs") {
        return std::abs(arg);
    }
    if (funcName == "sin") {
        return std::sin(arg);
    }
    if (funcName == "cos") {
        return std::cos(arg);
    }
    if (funcName == "log") {
        if (arg <= 0) {
            LOG_ERROR("log 参数非正: " + std::to_string(arg));
            throw CalculatorException("log 函数参数必须大于 0");
        }
        return std::log(arg);
    }
    if (funcName == "floor") {
        return std::floor(arg);
    }
    if (funcName == "ceil") {
        return std::ceil(arg);
    }
    
    LOG_ERROR("未知函数：" + funcName);
    throw SyntaxErrorException("未知函数：" + funcName);
}

double Calculator::evaluatePostfix(const std::vector<Token>& postfix) {
    struct StackValue {
        double value;
        std::string varName;
        bool isLValue;
        bool resolved;
        
        StackValue(double v) : value(v), isLValue(false), resolved(true) {}
        StackValue(const std::string& name) : value(0), varName(name), isLValue(true), resolved(false) {}
        StackValue(double v, const std::string& name) : value(v), varName(name), isLValue(true), resolved(true) {}
    };
    
    auto resolve = [this](StackValue& sv) -> double {
        if (!sv.resolved) {
            sv.value = symbolTable_.get(sv.varName);
            sv.resolved = true;
        }
        return sv.value;
    };
    
    std::stack<StackValue> stack;
    
    for (const Token& token : postfix) {
        if (token.type == TokenType::NUMBER) {
            stack.push(StackValue(token.numValue));
        }
        else if (token.type == TokenType::VARIABLE) {
            stack.push(StackValue(token.value));
        }
        else if (token.type == TokenType::FUNCTION) {
            if (stack.empty()) {
                throw SyntaxErrorException("函数缺少参数");
            }
            StackValue sv = stack.top(); stack.pop();
            double arg = resolve(sv);
            double result = performFunction(token.value, arg);
            stack.push(StackValue(result));
        }
        else if (token.type == TokenType::OPERATOR) {
            if (token.value == "=") {
                if (stack.size() < 2) {
                    throw SyntaxErrorException("赋值运算符缺少操作数");
                }
                StackValue right = stack.top(); stack.pop();
                StackValue left = stack.top(); stack.pop();
                
                if (!left.isLValue) {
                    throw SyntaxErrorException("赋值运算符左侧必须是变量");
                }
                if (isReserved(left.varName)) {
                    LOG_ERROR("尝试修改保留字: " + left.varName);
                    throw SyntaxErrorException("不能给保留字 '" + left.varName + "' 赋值");
                }
                
                double val = resolve(right);
                symbolTable_.set(left.varName, val);
                LOG_INFO("变量 '" + left.varName + "' 赋值为 " + std::to_string(val));
                
                stack.push(StackValue(val, left.varName));
            }
            else if (token.value == "u-" || token.value == "u+" || token.value == "!") {
                if (stack.empty()) {
                    throw SyntaxErrorException("运算符缺少操作数");
                }
                StackValue sv = stack.top(); stack.pop();
                double operand = resolve(sv);
                double result = performUnaryOperation(token.value, operand);
                stack.push(StackValue(result));
            }
            else {
                if (stack.size() < 2) {
                    throw SyntaxErrorException("运算符缺少操作数");
                }
                StackValue svRight = stack.top(); stack.pop();
                StackValue svLeft = stack.top(); stack.pop();
                double right = resolve(svRight);
                double left = resolve(svLeft);
                double result = performOperation(token.value, left, right);
                stack.push(StackValue(result));
            }
        }
    }
    
    if (stack.size() != 1) {
        throw SyntaxErrorException("表达式格式错误");
    }
    
    StackValue top = stack.top();
    return resolve(top);
}

double Calculator::performOperation(const std::string& op, double left, double right) {
    LOG_DEBUG("执行运算: " + std::to_string(left) + " " + op + " " + std::to_string(right));
    
    if (op == "+") {
        double result = left + right;
        if (std::isinf(result)) {
            LOG_WARN("加法运算溢出: " + std::to_string(left) + " + " + std::to_string(right));
        }
        return result;
    }
    if (op == "-") {
        double result = left - right;
        if (std::isinf(result)) {
            LOG_WARN("减法运算溢出: " + std::to_string(left) + " - " + std::to_string(right));
        }
        return result;
    }
    if (op == "*") {
        double result = left * right;
        if (std::isinf(result)) {
            LOG_WARN("乘法运算溢出: " + std::to_string(left) + " * " + std::to_string(right));
        }
        return result;
    }
    if (op == "/") {
        if (std::abs(right) < 1e-10) {
            LOG_ERROR("除零错误: " + std::to_string(left) + " / " + std::to_string(right));
            throw DivisionByZeroException();
        }
        return left / right;
    }
    if (op == "%") {
        if (std::abs(right) < 1e-10) {
            LOG_ERROR("取模除零错误: " + std::to_string(left) + " % " + std::to_string(right));
            throw DivisionByZeroException();
        }
        return std::fmod(left, right);
    }
    if (op == "^") {
        double result = std::pow(left, right);
        // 检查结果是否有效
        if (std::isnan(result)) {
            LOG_ERROR("幂运算结果为 NaN: " + std::to_string(left) + " ^ " + std::to_string(right));
            throw CalculatorException("幂运算结果无效（NaN）");
        }
        if (std::isinf(result)) {
            LOG_WARN("幂运算结果溢出为无穷: " + std::to_string(left) + " ^ " + std::to_string(right));
        }
        return result;
    }
    
    // 关系运算符（返回 0 或 1）
    if (op == ">")  return (left > right) ? 1.0 : 0.0;
    if (op == "<")  return (left < right) ? 1.0 : 0.0;
    if (op == ">=") return (left >= right) ? 1.0 : 0.0;
    if (op == "<=") return (left <= right) ? 1.0 : 0.0;
    if (op == "==") return (std::abs(left - right) < 1e-10) ? 1.0 : 0.0;
    if (op == "!=") return (std::abs(left - right) >= 1e-10) ? 1.0 : 0.0;
    
    // 逻辑运算符
    if (op == "&&") return ((left != 0.0) && (right != 0.0)) ? 1.0 : 0.0;
    if (op == "||") return ((left != 0.0) || (right != 0.0)) ? 1.0 : 0.0;
    
    LOG_ERROR("未知运算符：" + op);
    throw SyntaxErrorException("未知运算符：" + op);
}

double Calculator::performUnaryOperation(const std::string& op, double operand) {
    if (op == "u-") return -operand;
    if (op == "u+") return operand;
    if (op == "!") return (operand == 0.0) ? 1.0 : 0.0;
    
    throw SyntaxErrorException("未知一元运算符：" + op);
}

void Calculator::evaluateFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件：" + filename);
    }
    
    std::string line;
    int lineNum = 0;
    
    std::cout << "\n=== 批处理模式：" << filename << " ===" << std::endl;
    
    while (std::getline(file, line)) {
        lineNum++;
        
        // 跳过空行和注释
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        std::cout << "\n[行 " << lineNum << "] " << line << std::endl;
        
        try {
            double result = evaluate(line);
            std::cout << "  结果: " << std::fixed << std::setprecision(6) << result << std::endl;
        } catch (const CalculatorException& e) {
            std::cerr << "  " << e.what() << std::endl;
        }
    }
    
    file.close();
}

void Calculator::interactiveMode() {
    std::cout << "\n========================================" << std::endl;
    std::cout << "   高精度表达式计算器 v2.0" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "\n支持的功能：" << std::endl;
    std::cout << "  - 算术运算：+, -, *, /, %, ^(幂)" << std::endl;
    std::cout << "  - 关系运算：>, <, >=, <=, ==, !=" << std::endl;
    std::cout << "  - 逻辑运算：&&, ||, !" << std::endl;
    std::cout << "  - 变量赋值：x = 10" << std::endl;
    std::cout << "  - 内置常量：PI, E, SQRT2, SQRT3, PHI" << std::endl;
    std::cout << "\n命令：" << std::endl;
    std::cout << "  exit/quit       - 退出程序" << std::endl;
    std::cout << "  clear           - 清空变量表" << std::endl;
    std::cout << "  vars            - 显示所有变量" << std::endl;
    std::cout << "  :load <文件名>  - 从文件加载并执行表达式" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    std::string line;
    
    while (true) {
        std::cout << "> ";
        
        if (!std::getline(std::cin, line)) {
            break;  // EOF
        }
        
        // 去除首尾空格
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);
        
        if (line.empty()) {
            continue;
        }
        
        // 命令处理
        if (line == "exit" || line == "quit") {
            std::cout << "再见！" << std::endl;
            break;
        }
        
        if (line == "clear") {
            symbolTable_.clear();
            std::cout << "  变量表已清空" << std::endl;
            continue;
        }
        
        if (line == "vars") {
            symbolTable_.printAll();
            continue;
        }
        
        // 文件加载命令
        if (line.substr(0, 5) == ":load") {
            std::istringstream iss(line);
            std::string cmd, filename;
            iss >> cmd >> filename;
            
            if (filename.empty()) {
                std::cerr << "  错误：请指定文件名，例如 :load test.txt" << std::endl;
                continue;
            }
            
            try {
                std::cout << "  正在加载文件: " << filename << std::endl;
                evaluateFile(filename);
                std::cout << "  文件加载完成" << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "  文件加载失败: " << e.what() << std::endl;
            }
            continue;
        }
        
        // 计算表达式
        try {
            double result = evaluate(line);
            std::cout << "  结果: " << std::fixed << std::setprecision(6) << result << std::endl;
        } catch (const CalculatorException& e) {
            LOG_ERROR(std::string("表达式计算异常: ") + e.what());
            std::cerr << "  " << e.what() << std::endl;
        } catch (const std::exception& e) {
            LOG_ERROR(std::string("未知异常: ") + e.what());
            std::cerr << "  错误：" << e.what() << std::endl;
        }
    }
}

} // namespace calc
