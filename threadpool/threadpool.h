#pragma once

// 这个头文件定义了一个简单的线程池实现，包括阻塞队列和线程池类
// 使用了C++标准库的线程、互斥锁、条件变量等

using namespace std;

#include<functional>
#include<queue>
#include<thread>
#include<mutex>
#include<condition_variable>
#include<vector>
#include<mutex>
#include<condition_variable>
#include<vector>

// 阻塞队列模板类，用于线程安全的队列操作
// 支持阻塞弹出和非阻塞弹出
template <typename T>
class BlockingQueue{
    public:
    // 将元素推入队列，如果队列为空，会通知等待的线程
    void Push(const T &value){
        lock_guard<mutex> lock(mutex_);
        queue_.push(value);
        not_empty_.notify_one();  // 修正：应该是 notify_one
    }

    // 从队列中弹出元素
    // 如果队列为空且为阻塞模式，会等待直到有元素
    // 返回 true 表示成功弹出，false 表示失败（非阻塞模式下队列为空）
    bool Pop(T &value){
        unique_lock<mutex> lock(mutex_);
        not_empty_.wait(lock, [this]() { return !queue_.empty() || nonblock_; });  // 修正：添加锁和条件
        if (queue_.empty()) {
            return false;
        }
        value = queue_.front();
        queue_.pop();
        return true;
    }

    // 取消阻塞，让所有等待的线程停止等待
    void Cancel();

    private:
        bool nonblock_;  // 是否为非阻塞模式
        queue<T> queue_;  // 内部队列存储元素
        mutex mutex_;  // 互斥锁保护队列
        condition_variable not_empty_;  // 条件变量，用于等待队列非空
};

class ThreadPool{
    public:
        // 构造函数：创建指定数量的工作线程
        // threads_num: 线程池中的线程数量
        explicit ThreadPool(int threads_num); 

        // 析构函数：停止所有线程，清理资源
        ~ThreadPool();

        // 提交一个任务到线程池执行
        // task: 一个无参数无返回值的函数对象
        void Post(function<void()> task);

    private:
        BlockingQueue<function<void()>> task_queue_;  // 任务队列，存储待执行的任务
        vector<thread> workers_;  // 工作线程列表
};