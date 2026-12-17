#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "lab06/aviation.hpp"

int main() {
    lab06::MemoryStore store;
    lab06::AviationCommands commands(store, store);
    lab06::AviationQueries queries(store);
    lab06::FlightRegistry flights;
    lab06::CriterionRegistry criteria;

    flights.add("Regular", [](const lab06::FlightData& data) {
        return std::make_unique<lab06::RegularFlight>(data);
    });
    flights.add("Charter", [](const lab06::FlightData& data) {
        return std::make_unique<lab06::CharterFlight>(data);
    });
    criteria.add(
        "Distance interval",
        [](const std::vector<std::string>& values) {
            return std::make_unique<
                lab06::DistanceCriterion>(lab06::parseDouble(values.at(0)), lab06::parseDouble(values.at(1)));
        },
        {"Minimum distance, km", "Maximum distance, km"}
    );
    criteria.add(
        "Destination",
        [](const std::vector<std::string>& values) {
            return std::make_unique<lab06::DestinationCriterion>(values.at(0));
        },
        {"Destination"}
    );

    lab06::ConsoleMenu menu(commands, queries, flights, criteria, std::cin, std::cout);
    menu.run();
}
