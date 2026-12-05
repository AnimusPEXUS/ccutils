
#include <chrono>
#include <iostream>
#include <memory>

#include <experimental/scope>

#include <wayround_i2p/ccutils/errors/e.hpp>

#include <wayround_i2p/ccutils/signal/signal.hpp>

#include <wayround_i2p/ccutils/worker01/Worker01.hpp>

using error_ptr = wayround_i2p::ccutils::errors::error_ptr;

void worker_thr(
    std::function<bool()>              stop_flag_checker_function,
    std::function<void()>              set_working_status,
    std::function<void(error_ptr err)> start_failure_setter_function,
    std::function<void(error_ptr err)> work_failure_setter_function
)
{
    auto x = std::experimental::scope_exit(
        []()
        {
            std::cout << "worker function exit" << std::endl;
        }
    );

    set_working_status();

    bool ticker    = false;
    int  countdown = 10;
    for (;;)
    {
        if (stop_flag_checker_function())
        {
            std::cout << "got stop signal" << std::endl;
            break;
        }

        std::cout << "countdown: " << countdown << std::endl;
        if (countdown == 0)
        {
            std::cout << "  time to break" << std::endl;
            break;
        }

        ticker = !ticker;

        if (ticker)
        {
            std::cout << "tick" << std::endl;
        }
        else
        {
            std::cout << "tack" << std::endl;
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
        countdown--;
    }

    std::cout << "loop exit" << std::endl;
}

int main(int argc, char **args)
{
    auto w = wayround_i2p::ccutils::worker01::Worker01(&worker_thr);

    // w.setFunction();

    w.start();

    for (;;)
    {
        std::cout << "enter \"END\" to exit" << std::endl;
        std::string x;
        if (std::cin.eof())
        {
            break;
        }
        std::cin >> x;
        if (std::cin.eof())
        {
            break;
        }
        if (x == "END")
        {
            break;
        }
    }

    w.stop();

    std::cout << "waiting" << std::endl;

    std::cout << "   done" << std::endl;

    return 0;
}
