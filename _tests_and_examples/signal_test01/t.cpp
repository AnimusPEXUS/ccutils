
#include <chrono>
#include <iostream>
#include <memory>

#include <experimental/scope>

#include <wayround_i2p/ccutils/signal/signal.hpp>

template <class RetT, class... Args>
using Slot_shared = wayround_i2p::ccutils::signal::Slot_shared<RetT(Args...)>;

template <class RetT, class... Args>
using Signal_shared = wayround_i2p::ccutils::signal::Signal_shared<RetT(Args...)>;


void signal_handling_func()
{
    std::cout << "got signal" << std::endl;
}

int main(int argc, char **args)
{
    auto signal1 = wayround_i2p::ccutils::signal::Signal<void()>();

    auto slot1 = wayround_i2p::ccutils::signal::Slot<void()>::create(&signal_handling_func);

    signal1.connect(slot1);

    signal1.emit();

    return 0;
}
