# C++ 条件变量示例程序

这个项目演示了 C++ 中条件变量（condition_variable）的使用，包括线程同步和通信。

## 文件说明

- `main.cpp`: 主程序文件，包含条件变量和多线程示例
- `Makefile`: 编译配置文件

## 程序功能

该程序创建两个线程：
1. **工作线程**：等待数据准备就绪的信号
2. **发送线程**：设置数据就绪状态并通知工作线程

程序演示了：
- 互斥锁（mutex）的使用
- 条件变量（condition_variable）的等待和通知机制
- 线程间的同步通信

## 编译和运行

### 编译程序
```bash
make
```

### 运行程序
```bash
make run
```
或者直接：
```bash
./main
```

### 其他命令

- **清理生成的文件**：
  ```bash
  make clean
  ```

- **重新编译**：
  ```bash
  make rebuild
  ```

- **调试版本编译**：
  ```bash
  make debug
  ```

## 编译要求

- 需要支持 C++11 或更高版本的编译器（如 g++）
- 需要 pthread 库支持（用于多线程）

## 预期输出

程序运行时应该输出类似以下内容：
```
Worker: Waiting for work.
Sender: Data is ready.
Processing shared data.
Work done.
```

注意：由于线程调度的不确定性，输出顺序可能会略有不同。
