# ============================================
# 多阶段构建 - 编译阶段
# ============================================
FROM gcc:11 AS builder

# 设置工作目录
WORKDIR /build

# 安装 CMake
RUN apt-get update && \
    apt-get install -y cmake && \
    rm -rf /var/lib/apt/lists/*

# 复制源代码
COPY src/ ./src/
COPY CMakeLists.txt ./
COPY tests/ ./tests/

# 编译项目
RUN mkdir -p build && \
    cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release .. && \
    cmake --build . --config Release && \
    strip calculator

# ============================================
# 运行阶段 - 最小化镜像
# ============================================
FROM debian:11-slim

# 安装基础运行时依赖
RUN apt-get update && \
    apt-get install -y libstdc++6 && \
    rm -rf /var/lib/apt/lists/*

# 创建工作目录
WORKDIR /app

# 从构建阶段复制可执行文件
COPY --from=builder /build/build/calculator /app/
COPY --from=builder /build/tests/ /app/tests/

# 从构建阶段复制必要的 C++ 运行时库（解决版本兼容问题）
COPY --from=builder /usr/local/lib64/libstdc++.so.6 /usr/local/lib64/
COPY --from=builder /usr/local/lib64/libgcc_s.so.1 /usr/local/lib64/

# 更新动态链接器缓存
RUN ldconfig /usr/local/lib64

# 设置可执行权限
RUN chmod +x /app/calculator

# 设置环境变量
ENV LANG=C.UTF-8
ENV LC_ALL=C.UTF-8

# 创建非 root 用户
RUN useradd -m -u 1000 calculator && \
    chown -R calculator:calculator /app

USER calculator

# 默认运行交互式模式
CMD ["/app/calculator"]
