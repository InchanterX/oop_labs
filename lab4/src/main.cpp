#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>

#include "lab04/electronics.hpp"

int main() {
    using namespace lab04;

    Resistor resistor(50.0, 100.0, 5.0);
    Capacitor capacitor(50.0, 0.0001, true);
    Inductor inductor(50.0, 0.01, true);
    Collection components;
    components.add(resistor);
    components.add(capacitor);
    components.add(inductor);

    std::cout << std::boolalpha;
    for (std::size_t i = 0; i < components.size(); ++i) {
        const Component& component = components.at(i);
        std::cout << component << '\n';
        if (const auto* value = dynamic_cast<const Resistor*>(&component)) {
            std::cout << "Tolerance: " << (*value).tolerance() << " %\n";
        }
        if (const auto* value = dynamic_cast<const Capacitor*>(&component)) {
            std::cout << "Electrolytic: " << (*value).isElectrolytic() << '\n';
        }
        if (const auto* value = dynamic_cast<const Inductor*>(&component)) {
            std::cout << "Air core: " << (*value).isAirCore() << '\n';
        }
    }
    std::cout << "Total metric: " << components.metrics() << " Ohm\n";

    auto clone = components.at(1).clone();
    (*clone).setFrequency(100.0);
    std::cout << "Original: " << components.at(1) << '\n';
    std::cout << "Clone: " << *clone << '\n';
    std::cout << "As double: " << static_cast<double>(*clone) << '\n';
    std::cout << "Equal metrics: " << (*clone == components.at(1)) << '\n';

    std::stringstream stream;
    stream << std::setprecision(17) << resistor;
    Resistor restored;
    if (!(stream >> restored)) {
        std::cerr << "Read failed\n";
        return 1;
    }
    std::cout << "Restored: " << restored << '\n';

    Collection copy(components);
    copy.remove(0);
    Collection moved(std::move(copy));
    std::cout << "Original size: " << components.size() << ", moved size: " << moved.size() << '\n';
    std::cout << "Wrong cast is null: " << (dynamic_cast<const Inductor*>(&components.at(0)) == nullptr) << '\n';
    return 0;
}
