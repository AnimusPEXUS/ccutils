
#include <memory>
#include <thread>

#include <iostream>

#include <chrono>

#include <experimental/scope>

#include <wayround_i2p/ccutils/signal/signal.hpp>

void signal_handling_func()
{
    std::cout << "signal_handling_func() got signal" << std::endl;
}

/*
void wait_func()
{
    std::cout << "wait() got signal" << std::endl;
}
*/

int main(int argc, char **args)
{
    auto signal1 = wayround_i2p::ccutils::signal::Signal<>::create();

    auto slot1 = wayround_i2p::ccutils::signal::Slot<>::create(&signal_handling_func);

    //  auto slot2 = wayround_i2p::ccutils::signal::wait(signal1, &wait_func);

    signal1->connect(slot1);

    signal1->emit();
    std::this_thread::sleep_for(std::chrono::seconds(10));

    return 0;
}
