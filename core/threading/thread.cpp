// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "thread.h"

/*ciclo de vida*/

Thread::Thread(Mode p_mode)
    : m_mode(p_mode), m_running(false), m_stop(false) {}

Thread::~Thread() {
    wait_to_finish();
}

/*control de ejecucion*/

void Thread::start(std::function<void()> p_callable) {
    wait_to_finish();
    m_mode = MODE_SINGLE_TASK;
    m_running.store(true, std::memory_order_release);
    m_stop.store(false, std::memory_order_release);

    m_thread = std::thread([this, task = std::move(p_callable)]() {
        if (task) {
            task();
        }
        m_running.store(false, std::memory_order_release);
    });
}

void Thread::start_persistent() {
    if (m_running.load(std::memory_order_acquire)) return;

    // Asegura liberar cualquier handle joinable previo antes de reasignar std::thread
    wait_to_finish();

    m_mode = MODE_PERSISTENT;
    m_stop.store(false, std::memory_order_release);
    m_running.store(true, std::memory_order_release);
    m_thread = std::thread(&Thread::persistent_loop, this);
}

bool Thread::post_task(std::function<void()> p_task) {
    if (!p_task) return false;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        // Valida modo y bandera de detencion bajo mutex para evitar carreras con wait_to_finish
        if (m_mode != MODE_PERSISTENT || m_stop.load(std::memory_order_relaxed)) {
            return false;
        }
        m_task_queue.push(std::move(p_task));
    }

    m_cv.notify_one();
    return true;
}

void Thread::wait_to_finish() {
    // Evita autodeadlock si se invoca desde el mismo hilo administrado
    if (is_current_thread()) return;

    if (m_mode == MODE_PERSISTENT) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stop.store(true, std::memory_order_release);
        }
        m_cv.notify_all();
    }

    if (m_thread.joinable()) {
        m_thread.join();
    }

    m_running.store(false, std::memory_order_release);
}

/*consultas*/

bool Thread::is_alive() const {
    return m_running.load(std::memory_order_acquire);
}

bool Thread::is_current_thread() const {
    return m_thread.joinable() && (std::this_thread::get_id() == m_thread.get_id());
}

size_t Thread::get_pending_task_count() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_task_queue.size();
}

/*bucle persistente*/

void Thread::persistent_loop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this]() {
                return m_stop.load(std::memory_order_relaxed) || !m_task_queue.empty();
            });

            // Abandona el bucle solo tras drenar la cola completa al solicitar detencion
            if (m_stop.load(std::memory_order_relaxed) && m_task_queue.empty()) {
                break;
            }

            task = std::move(m_task_queue.front());
            m_task_queue.pop();
        }

        if (task) {
            task();
        }
    }

    m_running.store(false, std::memory_order_release);
}