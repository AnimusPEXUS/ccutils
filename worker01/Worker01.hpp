#ifndef WAYROUND_I2P_20260131_190131_5755760000
#define WAYROUND_I2P_20260131_190131_5755760000

#include <functional>
#include <future>
#include <memory>
#include <mutex>

#include <experimental/scope>

#include "wayround_i2p/ccutils/signal/signal.hpp"

namespace wayround_i2p::ccutils::worker01
{

template <class RetT, class... Args>
using Slot_shared = wayround_i2p::ccutils::signal::Slot_shared<RetT(Args...)>;

template <class RetT, class... Args>
using Signal_shared = wayround_i2p::ccutils::signal::Signal_shared<RetT(Args...)>;

enum WorkerStatus : unsigned char
{
    stopped,
    starting,
    working,
    stopping
};

using Worker01ThreadFunction = std::function<void(std::function<bool()> stop_flag_checker_function)>;

class Worker01I
{
  public:
    virtual int          start()     = 0;
    virtual void         stop()      = 0;
    virtual int          restart()   = 0;
    virtual WorkerStatus status()    = 0;
    virtual bool         isStopped() = 0;

    virtual void signal_started_connect(Slot_shared<void()> cb)        = 0;
    virtual void signal_working_connect(Slot_shared<void()> cb)        = 0;
    virtual void signal_stopped_connect(Slot_shared<void()> cb)        = 0;
    virtual void signal_status_changed_connect(Slot_shared<void()> cb) = 0;
};

class Worker01 : public Worker01I
{
  public:
    // NOTE: this is intentionnaly without ready to use std::shared_ptr creator:
    //       because, imo, most of the time you wish to use it on stack.
    //       so create via std::shared_ptr, if you need this, manually.

    // static std::shared_ptr<Worker01> create(Worker01ThreadFunction f);

    Worker01();
    Worker01(Worker01ThreadFunction f);
    ~Worker01();

    void setFunction(Worker01ThreadFunction f);

    int          start();
    void         stop();
    int          restart();
    WorkerStatus status();
    bool         isStopped();

    void signal_started_connect(Slot_shared<void()> cb);
    void signal_working_connect(Slot_shared<void()> cb);
    void signal_stopped_connect(Slot_shared<void()> cb);
    void signal_status_changed_connect(Slot_shared<void()> cb);

  private:
    std::thread            thr;
    Worker01ThreadFunction threaded_function;
    void                   threaded_function_wrapper();

    WorkerStatus                        _status   = stopped;
    bool                                stop_flag = false;
    std::mutex                          start_stop_mutex;
    std::shared_ptr<std::promise<void>> stop_promise;

    Signal_shared<void()> signal_started;
    Signal_shared<void()> signal_working;
    Signal_shared<void()> signal_stopped;
    Signal_shared<void()> signal_status_changed;
};

} // namespace wayround_i2p::ccutils::worker01

#endif
