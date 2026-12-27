#include <functional>
#include <iostream>
#include <memory>
#include <string>

// shared pointers work how I used to think references worked,
// keeping the referenced object alive until all of the 
// pointers/references are outscoped.
std::function<void()> make_greeter() {
    auto name = std::make_shared<std::string>("Daniel");
    return [name] { std::cout << "hi " << *name << "\n"; };
} // the local `name` is gone, but the lambda's copy keeps the string alive

int main() {
    auto greet = make_greeter();
    greet();    // hi Daniel
}
