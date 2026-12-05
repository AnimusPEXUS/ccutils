#ifndef WAYROUND_I2P_20261201_235922_2066850000
#define WAYROUND_I2P_20261201_235922_2066850000

#include <atomic>

#include <deque>
#include <memory>
#include <tuple>

#include <experimental/scope>

namespace wayround_i2p::ccutils::chan
{

template <class Args...>
class Chan;

template <class Args...>
using Chan_shared = std::shared_ptr<Chan<Args...>>;

template <class Args...>
class Chan
{
  private:
    std::size_t size = 0;

    std::recursive_mutex concurrency_mtx;

    std::mutex push_limit_mtx;
    std::mutex pull_limit_mtx;

  public:
    static Make(std::size_t size = 0)
    {
        auto ret     = Chan_shared(new Chan(size));
        ret->own_ptr = ret;
        return ret;
    }

  protected:
    Chan(std::size_t size = 0)
        : size(size)
    {
    }

  public:
    ~Chan();

  private:
    std::deque<std::tuple<Args...>> storage;

  public:
    void push(Args... args)
    {
        concurrency_mtx.lock();
        std::experimental::scope_exit(
            []()
            {
                mtx.unlock();
            }
        );
        push(std::tuple<Args...>(args...));
    }

    void push(std::tuple<Args...> unit)
    {
        concurrency_mtx.lock();
        std::experimental::scope_exit(
            [&]()
            {
                concurrency_mtx.unlock();
            }
        );

        if (size == 0)
        {
            storage.push_back(unit);
            push_limit_mtx.lock();
            push_limit_mtx.lock();
        }
        else
        {
            if (storage.size() == size)
            {
                push_limit_mtx.lock();
                push_limit_mtx.lock();
            }
            storage.push_back(unit);
        }
    }

    std::tuple<Args...> pull(std::tuple<Args...> &unit)
    {
        concurrency_mtx.lock();
        std::experimental::scope_exit(
            [&]()
            {
                concurrency_mtx.unlock();
            }
        );

        if (size == 0)
        {
            unit = storage.pop_front();
            push_limit_mtx.lock();
            push_limit_mtx.lock();
        }
        else
        {
            if (storage.size() == 0)
            {
                push_limit_mtx.lock();
                push_limit_mtx.lock();
            }
            storage.push_back(unit);
        }
    }
};

} // namespace wayround_i2p::ccutils::chan

#endif
