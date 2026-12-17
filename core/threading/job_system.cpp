// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "job_system.h"

/*estado de hilo local*/

static thread_local bool s_is_worker_thread = false;

/*ciclo de vida*/

JobSystem& JobSystem::get() {
    static JobSystem instance;
    return instance;
}

JobSystem::JobSystem()
    : m_stop(false), m_initialized(false) {}

JobSystem::~JobSystem() {
    shutdown();
}

void JobSystem::initialize(size_t p_thread_count) {
    // Evita reinicializar si el pool de hilos ya se encuentra activo
    if (m_initialized.load(std::memory_order_acquire)) return;

    // Reserva un hilo para el llamador principal cuando no se especifica cantidad
    if (p_thread_count == 0) {
        size_t hw = std::thread::hardware_concurrency();
        p_thread_count = (hw > 1) ? (hw - 1) : 1;
    }

    m_stop.store(false, std::memory_order_release);
    m_workers.reserve(p_thread_count);

    for (size_t i = 0; i < p_thread_count; ++i) {
        m_workers.emplace_back([this]() {
            worker_loop();
        });
    }

    m_initialized.store(true, std::memory_order_release);
}

void JobSystem::shutdown() {
    if (!m_initialized.load(std::memory_order_acquire)) return;

    // Marca detencion bajo mutex para evitar perder notificaciones en espera
    {
        std::lock_guard<std::mutex> lock(m_queue_mutex);
        m_stop.store(true, std::memory_order_release);
    }
    m_cv.notify_all();

    for (std::thread& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    m_workers.clear();
    m_initialized.store(false, std::memory_order_release);
}

/*despacho de tareas*/

bool JobSystem::enqueue_raw(std::function<void()> p_task) {
    if (!p_task) return false;

    {
        std::lock_guard<std::mutex> lock(m_queue_mutex);
        // Rechaza nuevas tareas si el sistema no esta activo o se encuentra en apagado
        if (!m_initialized.load(std::memory_order_relaxed) || m_stop.load(std::memory_order_relaxed)) {
            return false;
        }
        m_tasks.push(std::move(p_task));
    }

    m_cv.notify_one();
    return true;
}

void JobSystem::parallel_for(size_t p_count, const std::function<void(size_t start, size_t end)>& p_loop_func) {
    if (p_count == 0 || !p_loop_func) return;

    size_t worker_count = m_workers.size();
    // Ejecuta secuencialmente si no hay workers, la carga es trivial o es una llamada anidada desde un worker
    if (worker_count == 0 || s_is_worker_thread || p_count < (worker_count + 1) * 2) {
        p_loop_func(0, p_count);
        return;
    }

    // Reparte el trabajo equitativamente entre workers y el hilo invocador distribuyendo el residuo
    size_t total_slices = worker_count + 1;
    size_t base_chunk = p_count / total_slices;
    size_t remainder = p_count % total_slices;

    // Barrera local en stack para sincronizar finalizacion sin asignaciones en heap
    struct LocalBarrier {
        std::atomic<size_t> remaining;
        std::mutex mutex;
        std::condition_variable cv;
        explicit LocalBarrier(size_t p_total) : remaining(p_total) {}
    } barrier(worker_count);

    size_t cursor = 0;
    for (size_t i = 0; i < worker_count; ++i) {
        size_t slice_len = base_chunk + (i < remainder ? 1 : 0);
        size_t start = cursor;
        size_t end = start + slice_len;
        cursor = end;

        bool queued = enqueue_raw([start, end, &p_loop_func, &barrier]() {
            p_loop_func(start, end);
            if (barrier.remaining.fetch_sub(1, std::memory_order_acq_rel) == 1) {
                std::lock_guard<std::mutex> lock(barrier.mutex);
                barrier.cv.notify_one();
            }
        });

        // Si el pool rechazo la tarea durante un apagado, la ejecuta en linea para evitar deadlock
        if (!queued) {
            p_loop_func(start, end);
            barrier.remaining.fetch_sub(1, std::memory_order_acq_rel);
        }
    }

    // El hilo principal procesa la ultima porcion en paralelo con los workers
    p_loop_func(cursor, p_count);

    // Espera pasiva hasta que todos los workers completen su rango asignado
    if (barrier.remaining.load(std::memory_order_acquire) > 0) {
        std::unique_lock<std::mutex> lock(barrier.mutex);
        barrier.cv.wait(lock, [&barrier]() {
            return barrier.remaining.load(std::memory_order_acquire) == 0;
        });
    }
}

void JobSystem::wait_idle() {
    std::unique_lock<std::mutex> lock(m_queue_mutex);
    m_idle_cv.wait(lock, [this]() {
        return m_tasks.empty() && m_active_tasks == 0;
    });
}

/*consultas*/

size_t JobSystem::get_worker_count() const {
    return m_workers.size();
}

bool JobSystem::is_worker_thread() {
    return s_is_worker_thread;
}

/*bucle de trabajador*/

void JobSystem::worker_loop() {
    s_is_worker_thread = true;

    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(m_queue_mutex);
            m_cv.wait(lock, [this]() {
                return m_stop.load(std::memory_order_relaxed) || !m_tasks.empty();
            });

            // Finaliza el hilo solo cuando se ordeno detener y no quedan tareas pendientes
            if (m_stop.load(std::memory_order_relaxed) && m_tasks.empty()) {
                break;
            }

            task = std::move(m_tasks.front());
            m_tasks.pop();
            m_active_tasks++;
        }

        if (task) {
            task();
        }

        // Decrementa tareas activas y notifica a wait_idle si el pool quedo vacio
        {
            std::lock_guard<std::mutex> lock(m_queue_mutex);
            m_active_tasks--;
            if (m_tasks.empty() && m_active_tasks == 0) {
                m_idle_cv.notify_all();
            }
        }
    }

    s_is_worker_thread = false;
}