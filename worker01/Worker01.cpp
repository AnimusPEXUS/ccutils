
#include <wayround_i2p/ccutils/worker01/Worker01.hpp>

namespace wayround_i2p::ccutils::worker01
{

Worker01::Worker01()
    : __status(WorkerStatus::clean)
{
    reset();
}

Worker01::Worker01(Worker01ThreadFunction f)
    : Worker01()
{
    setFunction(f);
}

Worker01::~Worker01()
{
}

void Worker01::setFunction(Worker01ThreadFunction f)
{
    threaded_function = f;
}

int Worker01::reset()
{
    if (__status == WorkerStatus::clean)
    {
        return 0;
    }

    if (__status == WorkerStatus::stopped)
    {
        // worker can be reset if it's stopped
        change_status(WorkerStatus::clean, true);
        return 0;
    }

    return 1;
}

int Worker01::start()
{
    start_stop_mutex.lock();
    auto se01 = std::experimental::scope_exit(
        [&]()
        {
            start_stop_mutex.unlock();
        }
    );

    if (!threaded_function)
    {
        // todo: maybe use exception?
        return 2;
    }

    if (__status != WorkerStatus::clean)
    {
        // todo: maybe use exception?
        return 1;
    }

    stop_flag = false;

    change_status(WorkerStatus::starting);

    thr = std::thread(
        &Worker01::threaded_function_wrapper,
        this
    );

    thr.detach();

    return 0;
}

void Worker01::stop()
{
    start_stop_mutex.lock();
    auto se01 = std::experimental::scope_exit(
        [&]()
        {
            start_stop_mutex.unlock();
        }
    );
    stop_flag = true;
    change_status(WorkerStatus::stopping);
}

WorkerStatus Worker01::status()
{
    return __status;
}

bool Worker01::is_stop_flag()
{
    return stop_flag;
}

void Worker01::signal_starting_connect(Slot_shared<void()> cb)
{
    signal_starting.connect(cb);
}

void Worker01::signal_start_failed_connect(Slot_shared<void(error_ptr err)> cb)
{
    signal_start_failed.connect(cb);
}

void Worker01::signal_working_connect(Slot_shared<void()> cb)
{
    signal_working.connect(cb);
}

void Worker01::signal_work_failed_connect(Slot_shared<void(error_ptr err)> cb)
{
    signal_work_failed.connect(cb);
}

void Worker01::signal_stopping_connect(Slot_shared<void()> cb)
{
    signal_stopping.connect(cb);
}

void Worker01::signal_stopped_connect(Slot_shared<void()> cb)
{
    signal_stopped.connect(cb);
}

void Worker01::signal_status_changed_connect(Slot_shared<void(WorkerStatus)> cb)
{
    signal_status_changed.connect(cb);
}

void Worker01::signal_failure_connect(Slot_shared<void(error_ptr err)> cb)
{
    signal_failure.connect(cb);
}

void Worker01::threaded_function_wrapper()
{
    auto se01 = std::experimental::scope_exit(
        [&]()
        {
            change_status(WorkerStatus::stopped);
            if (start_failure)
            {
                signal_start_failed.emit(start_failure);
                signal_failure.emit(start_failure);
            }
            if (work_failure)
            {
                signal_work_failed.emit(work_failure);
                signal_failure.emit(work_failure);
            }
        }
    );
    threaded_function(
        [&]() -> bool
        { return stop_flag; },
        [&]()
        {
            change_status(WorkerStatus::working);
        },
        [&](error_ptr err)
        { start_failure = err; },
        [&](error_ptr err)
        { work_failure = err; }
    );
    stop();
}

void Worker01::change_status(WorkerStatus ns, bool force)
{
    if (force or ns > __status)
    {
        __status = ns;
        switch (ns)
        {
            case WorkerStatus::starting:
                signal_starting.emit();
                break;
            case WorkerStatus::working:
                signal_working.emit();
                break;
            case WorkerStatus::stopping:
                signal_stopping.emit();
                break;
            case WorkerStatus::stopped:
                signal_stopped.emit();
                break;
        }
        signal_status_changed.emit(ns);
    }
}

} // namespace wayround_i2p::ccutils::worker01
