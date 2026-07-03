#pragma once

#include "inferx/concurrency/bounded_queue.hpp"

#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace inferx::concurrency {

class ThreadPool {
  public:
    explicit ThreadPool(std::size_t worker_count, std::size_t queue_capacity = 1024)
        : queue_(queue_capacity) {
        const std::size_t count = worker_count == 0 ? 1 : worker_count;
        workers_.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            workers_.emplace_back([this](std::stop_token token) {
                while (!token.stop_requested()) {
                    auto task = queue_.pop(token);
                    if (!task)
                        break;
                    (*task)();
                }
            });
        }
    }

    ~ThreadPool() {
        shutdown();
    }
    ThreadPool(const ThreadPool &) = delete;
    ThreadPool &operator=(const ThreadPool &) = delete;

    template <typename Function>
    auto submit(Function &&function) -> std::future<std::invoke_result_t<Function>> {
        using ReturnType = std::invoke_result_t<Function>;
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(std::forward<Function>(function));
        auto future = task->get_future();
        if (!queue_.push([task] { (*task)(); })) {
            throw std::runtime_error("thread pool is shutting down");
        }
        return future;
    }

    void shutdown() {
        queue_.close();
        for (auto &worker : workers_)
            worker.request_stop();
        workers_.clear();
    }

  private:
    BoundedQueue<std::function<void()>> queue_;
    std::vector<std::jthread> workers_;
};

} // namespace inferx::concurrency
