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

template <class... Args>
class Slot;

template <class... Args>
using Slot_shared = std::shared_ptr<Slot<Args...>>;

template <class... Args>
using Slot_weak = std::weak_ptr<Slot<Args...>>;

template <class... Args>
class SlotC;

template <class... Args>
class Signal;

template <class... Args>
using Signal_shared = std::shared_ptr<Signal<Args...>>;

template <class... Args>
using Signal_weak = std::weak_ptr<Signal<Args...>>;

template <class... Args>
class Slot
{
  public:
    using slotted_function_type = std::function<void(Args...)>;

    static Slot_shared<Args...> create(slotted_function_type fun = nullptr)
    {
        auto ret     = Slot_shared<Args...>(new Slot(fun));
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

    void on_emission(Args... args)
    {
        if (!fun)
        {
            // todo: better exception needed
            throw "fun not set";
        }
        fun(args...);
        return;
    }

    Slot_shared<Args...> getOwnPtr()
    {
        return own_ptr.lock();
    }

  private:
    Slot_weak<Args...>    own_ptr;
    slotted_function_type fun;
};

// todo: I forgot what this is. - investigate and write some explanation.
template <class... Args>
class SlotC : public Slot_shared<Args...>
{
  public:
    SlotC(std::function<Args...> fun = nullptr)
        : Slot_shared<Args...>(Slot<Args...>::create(fun))
    {
    }

    ~SlotC()
    {
    }
};

template <class... Args>
class Signal
{
  public:
    using slot_type        = Slot<Args...>;
    using slot_type_shared = Slot_shared<Args...>;
    using slot_type_weak   = Slot_weak<Args...>;

    static Signal_shared<Args...> create()
    {
        auto ret     = Signal_shared<Args...>(new Signal());
        ret->own_ptr = ret;
        return ret;
    }

  protected:
    Signal()
    {
    }

  public:
    ~Signal()
    {
    }

  private:
    Signal_weak<Args...> own_ptr;

  public:
    Signal_shared<Args...> getOwnPtr()
    {
        return own_ptr.lock();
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

    void emit(Args... args)
    {
        std::deque<slot_type_weak> new_connected_slots;

        std::deque<slot_type_shared> shared_connected_slots;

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
            i->on_emission(args...);
        }

        for (auto i : shared_connected_slots)
        {
            new_connected_slots.push_back(i);
        }

        connected_slots = new_connected_slots;
    }

  private:
    std::deque<slot_type_weak> connected_slots;
};

// todo: make wait _for and _until functions.
//       timed waits require mutex modifications:
//       mutexes must be chackable
//       and excessive unlocks should be no problem
template <class... Args>
Slot_shared<Args...> wait(
    Signal_shared<Args...>       signal,
    std::function<void(Args...)> cb_ok
)
{
    auto s = Slot<Args...>::create(
        [cb_ok](Args... args) -> void
        {
            cb_ok(args...);
            // return {};
        }
    );

    signal->connect(s);
    return s;
}

} // namespace wayround_i2p::ccutils::signal

#endif
