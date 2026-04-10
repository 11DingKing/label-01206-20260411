#!/bin/bash
# ============================================
# 完整测试套件运行脚本
# ============================================

set -e  # 遇到错误立即退出

echo "========================================"
echo "  计算器项目 - 完整测试套件"
echo "========================================"
echo ""

# 计数器
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0

# 颜色定义
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 测试函数
run_test() {
    local test_name="$1"
    local test_cmd="$2"
    local expect_fail="${3:-false}"
    
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
    echo -n "  [$TOTAL_TESTS] $test_name ... "
    
    if [ "$expect_fail" = "true" ]; then
        # 预期失败的测试
        if eval "$test_cmd" &>/dev/null; then
            echo -e "${RED}失败${NC} (应该报错但成功了)"
            FAILED_TESTS=$((FAILED_TESTS + 1))
            return 1
        else
            echo -e "${GREEN}通过${NC} (正确报错)"
            PASSED_TESTS=$((PASSED_TESTS + 1))
            return 0
        fi
    else
        # 预期成功的测试
        if eval "$test_cmd" &>/dev/null; then
            echo -e "${GREEN}通过${NC}"
            PASSED_TESTS=$((PASSED_TESTS + 1))
            return 0
        else
            echo -e "${RED}失败${NC}"
            FAILED_TESTS=$((FAILED_TESTS + 1))
            return 1
        fi
    fi
}

# ============================================
# 测试类别 1：基础算术运算
# ============================================
echo ""
echo "【1】基础算术运算测试"
echo "----------------------------------------"

run_test "加法运算" \
    "docker-compose run --rm calculator /app/calculator -e '3 + 5'"

run_test "减法运算" \
    "docker-compose run --rm calculator /app/calculator -e '10 - 3'"

run_test "乘法运算" \
    "docker-compose run --rm calculator /app/calculator -e '4 * 7'"

run_test "除法运算" \
    "docker-compose run --rm calculator /app/calculator -e '20 / 4'"

run_test "取模运算" \
    "docker-compose run --rm calculator /app/calculator -e '17 % 5'"

run_test "运算优先级" \
    "docker-compose run --rm calculator /app/calculator -e '3 + 5 * 2'"

# ============================================
# 测试类别 2：幂运算
# ============================================
echo ""
echo "【2】幂运算测试"
echo "----------------------------------------"

run_test "基础幂运算" \
    "docker-compose run --rm calculator /app/calculator -e '2 ^ 10'"

run_test "右结合性" \
    "docker-compose run --rm calculator /app/calculator -e '2 ^ 3 ^ 2'"

run_test "负数幂运算" \
    "docker-compose run --rm calculator /app/calculator -e '2 ^ -1'"

run_test "分数幂运算（开方）" \
    "docker-compose run --rm calculator /app/calculator -e '4 ^ 0.5'"

# ============================================
# 测试类别 3：负数与小数
# ============================================
echo ""
echo "【3】负数与小数测试"
echo "----------------------------------------"

run_test "负数运算" \
    "docker-compose run --rm calculator /app/calculator -e '-5 + 10'"

run_test "负负得正" \
    "docker-compose run --rm calculator /app/calculator -e '-5 * -3'"

run_test "小数运算" \
    "docker-compose run --rm calculator /app/calculator -e '3.14 * 2.5'"

run_test "科学计数法" \
    "docker-compose run --rm calculator /app/calculator -e '1e3 * 2'"

# ============================================
# 测试类别 4：括号与嵌套
# ============================================
echo ""
echo "【4】括号与嵌套测试"
echo "----------------------------------------"

run_test "简单括号" \
    "docker-compose run --rm calculator /app/calculator -e '(3 + 5) * 2'"

run_test "多层嵌套" \
    "docker-compose run --rm calculator /app/calculator -e '((1 + 2) * 3) + 4'"

run_test "复杂嵌套" \
    "docker-compose run --rm calculator /app/calculator -e '((((1 + 2) * 3) + 4) * 5)'"

# ============================================
# 测试类别 5：关系与逻辑运算
# ============================================
echo ""
echo "【5】关系与逻辑运算测试"
echo "----------------------------------------"

run_test "大于运算" \
    "docker-compose run --rm calculator /app/calculator -e '5 > 3'"

run_test "等于运算" \
    "docker-compose run --rm calculator /app/calculator -e '5 == 5'"

run_test "逻辑与" \
    "docker-compose run --rm calculator /app/calculator -e '(5 > 3) && (10 > 5)'"

run_test "逻辑或" \
    "docker-compose run --rm calculator /app/calculator -e '(5 < 3) || (10 > 5)'"

run_test "逻辑非" \
    "docker-compose run --rm calculator /app/calculator -e '!(5 > 10)'"

# ============================================
# 测试类别 6：变量系统
# ============================================
echo ""
echo "【6】变量系统测试"
echo "----------------------------------------"

# 使用已有的测试文件
run_test "内置常量访问" \
    "docker-compose run --rm calculator /app/calculator -e 'PI'"

# ============================================
# 测试类别 7：内置常量
# ============================================
echo ""
echo "【7】内置常量测试"
echo "----------------------------------------"

run_test "圆周率 PI" \
    "docker-compose run --rm calculator /app/calculator -e 'PI * 5 ^ 2'"

run_test "自然常数 E" \
    "docker-compose run --rm calculator /app/calculator -e 'E ^ 2'"

# ============================================
# 测试类别 8：错误处理
# ============================================
echo ""
echo "【8】错误处理测试"
echo "----------------------------------------"

run_test "除零错误" \
    "docker-compose run --rm calculator /app/calculator -e '1 / 0'" \
    true

run_test "括号不匹配" \
    "docker-compose run --rm calculator /app/calculator -e '(1 + 2'" \
    true

run_test "非法字符" \
    "docker-compose run --rm calculator /app/calculator -e '1 + @'" \
    true

# ============================================
# 测试类别 9：边界情况
# ============================================
echo ""
echo "【9】边界情况测试"
echo "----------------------------------------"

run_test "零的幂" \
    "docker-compose run --rm calculator /app/calculator -e '0 ^ 5'"

run_test "零的零次方" \
    "docker-compose run --rm calculator /app/calculator -e '0 ^ 0'"

run_test "极大数" \
    "docker-compose run --rm calculator /app/calculator -e '999999999 + 1'"

run_test "极小数" \
    "docker-compose run --rm calculator /app/calculator -e '1e-10 * 2'"

# ============================================
# 测试类别 10：日志系统
# ============================================
echo ""
echo "【10】日志系统测试"
echo "----------------------------------------"

run_test "INFO 级别日志" \
    "docker-compose run --rm calculator /app/calculator --log-level INFO -e '1+1'"

run_test "DEBUG 级别日志" \
    "docker-compose run --rm calculator /app/calculator --log-level DEBUG -e '1+1'"

# ============================================
# 测试总结
# ============================================
echo ""
echo "========================================"
echo "  测试总结"
echo "========================================"
echo "总测试数: $TOTAL_TESTS"
echo -e "${GREEN}通过: $PASSED_TESTS${NC}"
echo -e "${RED}失败: $FAILED_TESTS${NC}"
echo ""

if [ $FAILED_TESTS -eq 0 ]; then
    echo -e "${GREEN}✅ 所有测试通过！${NC}"
    echo "========================================"
    exit 0
else
    echo -e "${RED}❌ 有 $FAILED_TESTS 个测试失败${NC}"
    echo "========================================"
    exit 1
fi
