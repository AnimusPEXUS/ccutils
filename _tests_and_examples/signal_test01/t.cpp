
#include <memory>
#include <thread>

#include <iostream>

#include <chrono>

#include <experimental/scope>

#include <wayround_i2p/ccutils/signal/signal.hpp>

// template <class RetT, class... Args>
// using Slot_shared = wayround_i2p::ccutils::signal::Slot_shared<RetT(Args...)>;

// template <class RetT, class... Args>
// using Signal_shared = wayround_i2p::ccutils::signal::Signal_shared<RetT(Args...)>;

void wait1_func(int v)
{
    std::cout << "wait1_func(" << v << ") got signal" << "\n";
}

void wait2_func(int v)
{
    std::cout << "wait2_func(" << v << ") got signal" << "\n";
}

void wait3_func(int v)
{
    std::cout << "wait3_func(" << v << ") got signal" << "\n";
}

int main(int argc, char **args)
{
    auto signal1 = wayround_i2p::ccutils::signal::Signal<void(int)>();

    auto slot1 = wayround_i2p::ccutils::signal::Slot<void(int)>::create(&wait1_func);

    signal1.connect(slot1);

    auto slot2 = wayround_i2p::ccutils::signal::wait(signal1, std::function<void(int)>(&wait2_func));

    auto slot3 = signal1.wait(std::function<void(int)>(&wait3_func));

    signal1.emit(1);

    signal1.emit(2);

    int sleep_dur = 5;

    std::cout << "sleeping " << sleep_dur << " seconds" << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(sleep_dur));

    return 0;
}
