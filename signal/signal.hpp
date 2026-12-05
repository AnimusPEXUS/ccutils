#ifndef WAYROUND_I2P_20260131_190131_5801780000
#define WAYROUND_I2P_20260131_190131_5801780000

#include <memory>

#include <deque>
#include <tuple>

#include <functional>

#include <mutex>

#include <wayround_i2p/ccutils/errors/e.hpp>

namespace wayround_i2p::ccutils::signal
{

using error_ptr = wayround_i2p::ccutils::errors::error_ptr;

template <class>
class Slot;

template <class RetT, class... Args>
class Slot<RetT(Args...)>;

template <class RetT, class... Args>
using Slot_shared = std::shared_ptr<Slot<RetT, Args...>>;

template <class RetT, class... Args>
using Slot_weak = std::weak_ptr<Slot<RetT, Args...>>;

template <class>
class SlotC;

template <class RetT, class... Args>
class SlotC<RetT(Args...)>;

template <class>
class Signal;

template <class RetT, class... Args>
class Signal<RetT(Args...)>;

template <class RetT, class... Args>
using Signal_shared = std::shared_ptr<Signal<RetT, Args...>>;

template <class RetT, class... Args>
using Signal_weak = std::weak_ptr<Signal<RetT, Args...>>;

template <class RetT, class... Args>
Slot_shared<RetT(Args...)> wait(
    Signal<RetT(Args...)> &signal_,
    RetT (*cb_ok)(Args... args)
);

template <class RetT, class... Args>
Slot_shared<RetT(Args...)> wait(
    Signal<RetT(Args...)>       &signal_,
    std::function<RetT(Args...)> cb_ok
);

template <class RetT, class... Args>
class Slot<RetT(Args...)>
{
  public:
    using slotted_function_type = std::function<RetT(Args...)>;

    static Slot_shared<RetT(Args...)> create(slotted_function_type fun = nullptr)
    {
        auto ret     = Slot_shared<RetT(Args...)>(new Slot(fun));
        ret->own_ptr = ret;
        return ret;
    }

  protected:
    Slot(slotted_function_type fun = nullptr)
        : fun(fun)
    {
    }

  public:
    ~Slot()
    {
    }

    void setFun(slotted_function_type fun)
    {
        this->fun = fun;
    }

    RetT on_emission(Args... args)
    {
        if (!fun)
        {
            // todo: better exception needed
            throw "fun not set";
        }
        return fun(args...);
    }

    Slot_shared<RetT(Args...)> getOwnPtr()
    {
        return own_ptr.lock();
    }

  private:
    Slot_weak<RetT(Args...)> own_ptr;
    slotted_function_type    fun;
};

template <class RetT, class... Args>
class SlotC<RetT(Args...)> : public Slot_shared<RetT(Args...)>
{
  public:
    SlotC(std::function<RetT(Args...)> fun = nullptr)
        : Slot_shared<RetT(Args...)>(Slot<RetT(Args...)>::create(fun))
    {
    }

    ~SlotC()
    {
    }
};

template <class RetT, class... Args>
class Signal<RetT(Args...)>
{
  public:
    using slot_type        = Slot<RetT(Args...)>;
    using slot_type_shared = Slot_shared<RetT(Args...)>;
    using slot_type_weak   = Slot_weak<RetT(Args...)>;

    /**
     note: the point here is to remove second parameter from function if
           it's result type is void. I don't know how better to do it, so here
           are some bdsm with std::conditionals.
    */
    using cb_on_result_function = std::conditional<
        std::same_as<RetT, void>,
        std::function<void(slot_type_shared slot)>,
        std::function<
            void(
                slot_type_shared                                      slot,
                std::conditional<std::same_as<RetT, void>, int, RetT> result // yes, here conditional always result in RetT
            )>>::type;

    Signal(cb_on_result_function cb_on_result = nullptr)
        : cb_on_result(cb_on_result)
    {
    }

  public:
    ~Signal()
    {
    }

  private:
    std::deque<slot_type_weak> connected_slots;
    cb_on_result_function      cb_on_result;

  public:
    void set_cb_on_result(cb_on_result_function cb_on_result)
    {
        this->cb_on_result = cb_on_result;
    }

    void connect(slot_type_shared slot_)
    {
        for (const auto &i : connected_slots)
        {
            if (i.lock() == slot_)
            {
                return;
            }
        }
        connected_slots.push_back(slot_);
    }

    void disconnect(slot_type_shared slot_)
    {
        std::deque<slot_type_weak> new_connected_slots;

        for (auto i : connected_slots)
        {
            if (i.lock() != slot_)
            {
                new_connected_slots.push_back(i);
            }
        }

        connected_slots = new_connected_slots;
    }

    Slot_shared<RetT(Args...)> wait(
        RetT (*cb_ok)(Args... args)
    )
    {
        return ::wayround_i2p::ccutils::signal::wait(*this, cb_ok);
    }

    Slot_shared<RetT(Args...)> wait(
        std::function<RetT(Args...)> cb_ok
    )
    {
        return ::wayround_i2p::ccutils::signal::wait(*this, cb_ok);
    }

    // todo: timed waits require mutex modifications:
    //       mutexes must be chackable
    //       and excessive unlocks should be no problem
    /*
        std::tuple<
            bool,
            error_ptr,
            std::tuple<Args...>>
            wait_for(
                const std::chrono::duration<Rep, Period> &timeout_duration
            )
        {
             std::tuple<Args...> ret;

            std::timed_mutex mtx;
            mtx.lock();

            RetT waiter_func(Args... args)
            {
                ret = std::tuple<Args...>(args...);
                mtx.unlock();
                return {};
            }

            auto s = Slot<RetT, Args...>::create(&waiter_func);

            connect(s);

            mtx.lock();

            return ret;
        }

        std::tuple<
            bool,
            error_ptr,
            std::tuple<Args...>>
            wait_until(
                const std::chrono::time_point<Clock, Duration> &timeout_time
            )
        {
            std::tuple<Args...> ret;

            RetT waiter_waiter(Args... args)
            {
                ret = (RetT, args...);
                return {};
            }

            Slot<RetT, Args...>::create(&waiter_waiter)
        }
    */

    // note: emit doesn't creates new threads nor it uses std::async().
    //       emit simply calls slots' functions,
    //       so use threading or async in your function, if needed.
    void emit(Args... args)
    {
        std::deque<slot_type_weak> new_connected_slots;

        std::deque<slot_type_shared> shared_connected_slots;

        // locking slots to ensure they won't be destroyed during this
        // function main code run + excluding already destroyed slots
        for (auto i : connected_slots)
        {
            auto x = i.lock();
            if (x)
            {
                shared_connected_slots.push_back(x);
            }
        }

        for (auto i : shared_connected_slots)
        {
            if constexpr (std::same_as<RetT, void>)
            {
                i->on_emission(args...);
                if (cb_on_result)
                {
                    cb_on_result(i);
                }
            }
            else
            {
                auto ret = i->on_emission(args...);
                if (cb_on_result)
                {
                    cb_on_result(i, ret);
                }
            }
        }

        // unlocking slots
        for (auto i : shared_connected_slots)
        {
            new_connected_slots.push_back(i);
        }

        // todo: maybe copying isn't best strategy and editing
        //       connected_slots inplace is better
        connected_slots = new_connected_slots;
    }
};

template <class RetT, class... Args>
Slot_shared<RetT(Args...)> wait(
    Signal<RetT(Args...)> &signal_,
    RetT (*cb_ok)(Args... args)
)
{
    return wait(signal_, std::function<RetT(Args...)>(cb_ok));
}

template <class RetT, class... Args>
Slot_shared<RetT(Args...)> wait(
    Signal<RetT(Args...)>       &signal_,
    std::function<RetT(Args...)> cb_ok
)
{
    auto s = Slot<RetT(Args...)>::create(cb_ok);
    signal_.connect(s);
    return s;
}

} // namespace wayround_i2p::ccutils::signal

#endif
