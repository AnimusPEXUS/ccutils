#ifndef WAYROUND_I2P_20260131_190131_5755760000
#define WAYROUND_I2P_20260131_190131_5755760000

#include <functional>
#include <future>
#include <memory>
#include <mutex>

#include <experimental/scope>

#include <wayround_i2p/ccutils/errors/e.hpp>
#include <wayround_i2p/ccutils/signal/signal.hpp>

namespace wayround_i2p::ccutils::worker01
{

template <class RetT, class... Args>
using Slot_shared = wayround_i2p::ccutils::signal::Slot_shared<RetT, Args...>;

template <class RetT, class... Args>
using Signal_shared = wayround_i2p::ccutils::signal::Signal_shared<RetT, Args...>;

template <class RetT, class... Args>
using Signal = wayround_i2p::ccutils::signal::Signal<RetT, Args...>;

using error_ptr = wayround_i2p::ccutils::errors::error_ptr;

enum class WorkerStatus : unsigned char
{
    clean,
    starting,
    working,
    stopping,
    stopped
};

using Worker01ThreadFunction = std::function<void(
    std::function<bool()>              stop_flag_checker_function,
    std::function<void()>              set_working_status,
    std::function<void(error_ptr err)> start_failure_setter_function,
    std::function<void(error_ptr err)> work_failure_setter_function
)>;

class WorkerI
{
  public:
    virtual int reset() = 0;

    virtual int          start()  = 0;
    virtual void         stop()   = 0;
    virtual WorkerStatus status() = 0;

    virtual void signal_starting_connect(Slot_shared<void()> cb)                   = 0;
    virtual void signal_start_failed_connect(Slot_shared<void(error_ptr err)> cb)  = 0;
    virtual void signal_working_connect(Slot_shared<void()> cb)                    = 0;
    virtual void signal_work_failed_connect(Slot_shared<void(error_ptr err)> cb)   = 0;
    virtual void signal_stopping_connect(Slot_shared<void()> cb)                   = 0;
    virtual void signal_stopped_connect(Slot_shared<void()> cb)                    = 0;
    virtual void signal_status_changed_connect(Slot_shared<void(WorkerStatus)> cb) = 0;
    virtual void signal_failure_connect(Slot_shared<void(error_ptr err)> cb)       = 0;
};

class Worker01;

using Worker01_shared = std::shared_ptr<Worker01>;
using Worker01_weak   = std::weak_ptr<Worker01>;

class Worker01 : public WorkerI
{
  public:
    static Worker01_shared create(Worker01ThreadFunction f);

    Worker01();
    Worker01(Worker01ThreadFunction f);
    ~Worker01();

    void setFunction(Worker01ThreadFunction f);

    // worker can be reset if it's stopped
    int reset();

    int          start();
    void         stop();
    WorkerStatus status();

    bool is_stop_flag();

    void signal_starting_connect(Slot_shared<void()> cb);
    void signal_start_failed_connect(Slot_shared<void(error_ptr err)> cb);
    void signal_working_connect(Slot_shared<void()> cb);
    void signal_work_failed_connect(Slot_shared<void(error_ptr err)> cb);
    void signal_stopping_connect(Slot_shared<void()> cb);
    void signal_stopped_connect(Slot_shared<void()> cb);
    void signal_status_changed_connect(Slot_shared<void(WorkerStatus)> cb);
    void signal_failure_connect(Slot_shared<void(error_ptr err)> cb);

    error_ptr get_start_error();
    error_ptr get_work_error();
    error_ptr get_error();

  private:
    std::thread            thr;
    Worker01ThreadFunction threaded_function;
    void                   threaded_function_wrapper();

    bool cleared = false;

    WorkerStatus __status = WorkerStatus::clean;
    void         change_status(WorkerStatus ns, bool force = false);

    bool       stop_flag = false;
    std::mutex start_stop_mutex;

    error_ptr start_failure;
    error_ptr work_failure;

    Signal<void()>             signal_starting;
    Signal<void(error_ptr)>    signal_start_failed;
    Signal<void()>             signal_working;
    Signal<void(error_ptr)>    signal_work_failed;
    Signal<void()>             signal_stopping;
    Signal<void()>             signal_stopped;
    Signal<void(WorkerStatus)> signal_status_changed;
    Signal<void(error_ptr)>    signal_failure;
};

} // namespace wayround_i2p::ccutils::worker01

#endif
