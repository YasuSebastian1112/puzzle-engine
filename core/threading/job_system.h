// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <memory>
#include <type_traits>
#include <atomic>

class JobSystem {
public:
    /*ciclo de vida*/
    static JobSystem& get();

    void initialize(size_t p_thread_count = 0);
    void shutdown();

    /*despacho de tareas*/
    bool enqueue_raw(std::function<void()> p_task);

    // Encola una tarea generica con retorno asincrono mediante std::future
    template<typename F, typename... Args>
    auto enqueue(F&& p_func, Args&&... p_args)
        -> std::future<typename std::invoke_result<F, Args...>::type> {

        using return_type = typename std::invoke_result<F, Args...>::type;

        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(p_func), std::forward<Args>(p_args)...)
        );

        std::future<return_type> res = task->get_future();
        if (!enqueue_raw([task]() { (*task)(); })) {
            (*task)();
        }
        return res;
    }

    void parallel_for(size_t p_count, const std::function<void(size_t start, size_t end)>& p_loop_func);
    void wait_idle();

    /*consultas*/
    size_t get_worker_count() const;
    bool is_initialized() const { return m_initialized.load(std::memory_order_acquire); }
    static bool is_worker_thread();

private:
    /*estado interno*/
    JobSystem();
    ~JobSystem();

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    void worker_loop();

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_tasks;
    std::mutex m_queue_mutex;
    std::condition_variable m_cv;
    std::condition_variable m_idle_cv;

    size_t m_active_tasks = 0;
    std::atomic<bool> m_stop;
    std::atomic<bool> m_initialized;
};