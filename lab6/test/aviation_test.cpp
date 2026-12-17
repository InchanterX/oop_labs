#include "lab06/aviation.hpp"

#include <cmath>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace lab06 {
namespace {

class AviationTest : public ::testing::Test {
protected:
    MemoryStore store;
    AviationCommands commands{store, store};
    AviationQueries queries{store};
    AllCriterion all;

    void SetUp() override {
        commands.addAircraft({1, "A320", 180});
        commands.addAircraft({2, "B737", 160});
        commands.addPilot({1, "Ivan Petrov"});
        commands.addPilot({2, "Anna Sokolova"});
    }

    void addFlights() {
        commands.addFlight(std::make_unique<RegularFlight>(FlightData{1, 1, 1, "Kazan", 1'000.0}));
        commands.addFlight(std::make_unique<CharterFlight>(FlightData{2, 1, 1, "Sochi", 2'000.0}));
        commands.addFlight(std::make_unique<RegularFlight>(FlightData{3, 2, 2, "Kazan", 2'000.0}));
    }
};

TEST_F(AviationTest, AircraftAndPilotCrud) {
    EXPECT_EQ(queries.aircraft(1).model, "A320");
    EXPECT_EQ(queries.pilot(1).name, "Ivan Petrov");
    EXPECT_EQ(queries.aircraftList().size(), 2U);
    EXPECT_EQ(queries.pilotList().size(), 2U);
    commands.updateAircraft({1, "A321", 220});
    commands.updatePilot({1, "Ivan Sidorov"});
    EXPECT_EQ(queries.aircraft(1).capacity, 220);
    EXPECT_EQ(queries.pilot(1).name, "Ivan Sidorov");
    commands.removeAircraft(1);
    commands.removePilot(1);
    EXPECT_THROW(queries.aircraft(1), std::out_of_range);
    EXPECT_THROW(queries.pilot(1), std::out_of_range);
    EXPECT_EQ(queries.aircraftList().size(), 1U);
    EXPECT_EQ(queries.pilotList().size(), 1U);
}

TEST_F(AviationTest, InvalidAndDuplicateRecordsLeaveDataUnchanged) {
    EXPECT_THROW(commands.addAircraft({1, "Other", 50}), std::invalid_argument);
    EXPECT_THROW(commands.addPilot({1, "Other"}), std::invalid_argument);
    EXPECT_THROW(commands.addAircraft({0, "A320", 180}), std::invalid_argument);
    EXPECT_THROW(commands.addAircraft({3, "   ", 180}), std::invalid_argument);
    EXPECT_THROW(commands.updateAircraft({1, "A320", 0}), std::invalid_argument);
    EXPECT_THROW(commands.addPilot({3, "\t"}), std::invalid_argument);
    EXPECT_THROW(commands.addPilot({-1, "Name"}), std::invalid_argument);
    EXPECT_THROW(commands.updatePilot({1, ""}), std::invalid_argument);
    EXPECT_EQ(queries.aircraft(1).capacity, 180);
    EXPECT_EQ(queries.pilot(1).name, "Ivan Petrov");
    EXPECT_EQ(queries.aircraftList().size(), 2U);
    EXPECT_EQ(queries.pilotList().size(), 2U);
}

TEST_F(AviationTest, MissingRecordsAreReported) {
    EXPECT_THROW(queries.flight(99), std::out_of_range);
    EXPECT_THROW(commands.updateAircraft({99, "A320", 180}), std::out_of_range);
    EXPECT_THROW(commands.updatePilot({99, "Name"}), std::out_of_range);
    EXPECT_THROW(commands.updateFlight((FlightData{99, 1, 1, "Kazan", 100.0})), std::out_of_range);
    EXPECT_THROW(commands.removeAircraft(99), std::out_of_range);
    EXPECT_THROW(commands.removePilot(99), std::out_of_range);
    EXPECT_THROW(commands.removeFlight(99), std::out_of_range);
    EXPECT_EQ(queries.aircraftList().size(), 2U);
}

TEST_F(AviationTest, FlightCrudPreservesDynamicType) {
    addFlights();
    EXPECT_EQ(queries.flight(2).type, "Charter");
    commands.updateFlight({2, 2, 0, "Omsk", 3'000.0});
    const auto updated = queries.flight(2);
    EXPECT_EQ(updated.type, "Charter");
    EXPECT_EQ(updated.data.aircraftId, 2);
    EXPECT_FALSE(updated.data.pilotId);
    EXPECT_EQ(updated.data.destination, "Omsk");
    EXPECT_DOUBLE_EQ(updated.operatingCost, 290'000.0);
    commands.removeFlight(2);
    EXPECT_THROW(queries.flight(2), std::out_of_range);
    EXPECT_EQ(queries.count(all), 2U);
}

TEST_F(AviationTest, FlightRelationsAndDuplicateIdsAreValidated) {
    EXPECT_THROW(
        commands.addFlight(std::make_unique<RegularFlight>(FlightData{1, 99, 1, "Kazan", 100.0})),
        std::out_of_range
    );
    EXPECT_THROW(
        commands.addFlight(std::make_unique<RegularFlight>(FlightData{1, 1, 99, "Kazan", 100.0})),
        std::out_of_range
    );
    EXPECT_THROW(commands.addFlight(nullptr), std::invalid_argument);
    EXPECT_EQ(queries.count(all), 0U);
    addFlights();
    EXPECT_THROW(
        commands.addFlight(std::make_unique<CharterFlight>(FlightData{1, 2, 2, "Omsk", 100.0})),
        std::invalid_argument
    );
    EXPECT_THROW(commands.updateFlight((FlightData{1, 99, 1, "Omsk", 100.0})), std::out_of_range);
    EXPECT_THROW(commands.updateFlight((FlightData{1, 1, 99, "Omsk", 100.0})), std::out_of_range);
    EXPECT_EQ(queries.flight(1).data.destination, "Kazan");
    EXPECT_EQ(queries.count(all), 3U);
}

TEST_F(AviationTest, FlightValueValidationAndUpdateGuarantee) {
    FlightData data{1, 1, 0, "Kazan", 100.0};
    RegularFlight flight(data);
    for (double invalid :
         {0.0,
          -1.0,
          std::numeric_limits<double>::infinity(),
          std::numeric_limits<double>::quiet_NaN(),
          std::numeric_limits<double>::max()})
    {
        data.distanceKm = invalid;
        EXPECT_THROW(flight.update(data), std::invalid_argument);
        EXPECT_DOUBLE_EQ(flight.data().distanceKm, 100.0);
    }
    data = flight.data();
    data.destination = " ";
    EXPECT_THROW(flight.update(data), std::invalid_argument);
    data = flight.data();
    data.id = 2;
    EXPECT_THROW(flight.update(data), std::invalid_argument);
    data = flight.data();
    data.pilotId = -1;
    EXPECT_THROW(flight.update(data), std::invalid_argument);
    EXPECT_EQ(flight.data().id, 1);
    EXPECT_EQ(flight.data().destination, "Kazan");
}

TEST_F(AviationTest, AircraftDeletionIsBlockedUntilAllItsFlightsAreRemoved) {
    addFlights();
    EXPECT_THROW(commands.removeAircraft(1), std::logic_error);
    EXPECT_EQ(queries.aircraft(1).model, "A320");
    commands.removeFlight(1);
    EXPECT_THROW(commands.removeAircraft(1), std::logic_error);
    commands.removeFlight(2);
    EXPECT_NO_THROW(commands.removeAircraft(1));
    EXPECT_EQ(queries.flight(3).data.aircraftId, 2);
}

TEST_F(AviationTest, PilotDeletionDetachesOnlyAffectedFlights) {
    addFlights();
    const double total = queries.totalCost(all);
    commands.removePilot(1);
    EXPECT_THROW(queries.pilot(1), std::out_of_range);
    EXPECT_FALSE(queries.flight(1).data.pilotId);
    EXPECT_FALSE(queries.flight(2).data.pilotId);
    EXPECT_EQ(queries.flight(3).data.pilotId, 2);
    EXPECT_EQ(queries.count(all), 3U);
    EXPECT_DOUBLE_EQ(queries.totalCost(all), total);
    auto data = queries.flight(1).data;
    data.pilotId = 2;
    commands.updateFlight(data);
    EXPECT_EQ(queries.flight(1).data.pilotId, 2);
    EXPECT_THROW(commands.removeAircraft(1), std::logic_error);
}

TEST_F(AviationTest, TypesHaveDifferentBehaviorThroughBaseInterface) {
    std::unique_ptr<Flight> regular = std::make_unique<RegularFlight>(FlightData{1, 1, {}, "Kazan", 1'000.0});
    std::unique_ptr<Flight> charter = std::make_unique<CharterFlight>(FlightData{2, 1, {}, "Kazan", 1'000.0});
    EXPECT_DOUBLE_EQ(regular->operatingCost(), 100'000.0);
    EXPECT_DOUBLE_EQ(charter->operatingCost(), 130'000.0);
    EXPECT_NE(regular->type(), charter->type());
}

TEST_F(AviationTest, SearchSupportsInclusiveIntervalsExactDestinationsAndComposition) {
    addFlights();
    EXPECT_EQ(queries.count(DistanceCriterion(1'000.0, 2'000.0)), 3U);
    EXPECT_EQ(queries.count(DistanceCriterion(2'000.0, 2'000.0)), 2U);
    const RegularFlight adjacentFlight({99, 1, 0, "Kazan", std::nextafter(1'000.0, 2'000.0)});
    EXPECT_TRUE(DistanceCriterion(1'000.0, 1'000.0).matches(adjacentFlight));
    const RegularFlight
        outsideInterval({100, 1, 0, "Kazan", 1'000.0 + 8.0 * std::numeric_limits<double>::epsilon() * 1'000.0});
    EXPECT_FALSE(DistanceCriterion(1'000.0, 1'000.0).matches(outsideInterval));
    EXPECT_EQ(queries.count(DestinationCriterion("Kazan")), 2U);
    EXPECT_EQ(queries.count(DestinationCriterion("kazan")), 0U);
    std::vector<std::unique_ptr<FlightCriterion>> criteria;
    criteria.push_back(std::make_unique<DestinationCriterion>("Kazan"));
    criteria.push_back(std::make_unique<DistanceCriterion>(1'500.0, 2'500.0));
    AndCriterion combined(std::move(criteria));
    const auto selected = queries.select(combined);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected.front().data.id, 3);
    EXPECT_EQ(queries.count(AndCriterion(std::vector<std::unique_ptr<FlightCriterion>>{})), 3U);
    EXPECT_THROW(DistanceCriterion(2.0, 1.0), std::invalid_argument);
    EXPECT_THROW(DistanceCriterion(-1.0, 1.0), std::invalid_argument);
    EXPECT_THROW(DistanceCriterion(0.0, std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(DestinationCriterion(" "), std::invalid_argument);
}

TEST_F(AviationTest, StatisticsAndTopHandleEmptySelectionsAndTies) {
    double average = -1.0;
    EXPECT_DOUBLE_EQ(queries.totalCost(all), 0.0);
    EXPECT_FALSE(queries.averageDistance(all, average));
    EXPECT_DOUBLE_EQ(average, 0.0);
    EXPECT_TRUE(queries.topByDistance(5, all).empty());
    addFlights();
    EXPECT_DOUBLE_EQ(queries.totalCost(all), 510'000.0);
    ASSERT_TRUE(queries.averageDistance(all, average));
    EXPECT_NEAR(average, 5'000.0 / 3.0, std::numeric_limits<double>::epsilon() * 5'000.0);
    EXPECT_DOUBLE_EQ(queries.totalCost(DestinationCriterion("Kazan")), 300'000.0);
    ASSERT_TRUE(queries.averageDistance(DestinationCriterion("Kazan"), average));
    EXPECT_DOUBLE_EQ(average, 1'500.0);
    EXPECT_FALSE(queries.averageDistance(DestinationCriterion("Omsk"), average));
    EXPECT_TRUE(queries.topByDistance(0, all).empty());
    const auto top = queries.topByDistance(2, all);
    ASSERT_EQ(top.size(), 2U);
    EXPECT_EQ(top[0].data.id, 2);
    EXPECT_EQ(top[1].data.id, 3);
    EXPECT_EQ(queries.topByDistance(100, all).size(), 3U);
    const auto filtered = queries.topByDistance(1, DestinationCriterion("Kazan"));
    ASSERT_EQ(filtered.size(), 1U);
    EXPECT_EQ(filtered.front().data.id, 3);
    EXPECT_EQ(queries.count(all), 3U);
}

TEST_F(AviationTest, ConditionalDeletionPreservesOtherRecordsAndReleasesAircraft) {
    addFlights();
    EXPECT_EQ(commands.removeFlights(DestinationCriterion("Missing")), 0U);
    EXPECT_EQ(commands.removeFlights(DestinationCriterion("Kazan")), 2U);
    EXPECT_EQ(queries.count(all), 1U);
    EXPECT_EQ(queries.flight(2).data.destination, "Sochi");
    EXPECT_NO_THROW(commands.removeAircraft(2));
    EXPECT_THROW(commands.removeAircraft(1), std::logic_error);
    EXPECT_EQ(queries.pilotList().size(), 2U);
    EXPECT_EQ(commands.removeFlights(all), 1U);
    EXPECT_NO_THROW(commands.removeAircraft(1));
}

class TestFlight final : public Flight {
public:
    explicit TestFlight(const FlightData& data) : Flight(data) {}
    std::string type() const override {
        return "Test type";
    }
    double operatingCost() const override {
        return 42.0;
    }
};

class TestCriterion final : public FlightCriterion {
public:
    bool matches(const Flight& flight) const override {
        return flight.operatingCost() < 100.0;
    }
};

TEST_F(AviationTest, RegisteredExtensionsWorkInExistingMenuAndServices) {
    FlightRegistry flights;
    CriterionRegistry criteria;
    flights.add("New flight", [](const FlightData& data) {
        return std::make_unique<TestFlight>(data);
    });
    criteria.add("New criterion", [](const std::vector<std::string>&) {
        return std::make_unique<TestCriterion>();
    });
    std::istringstream input("11\n1\n7\n1\n0\nOmsk\n100\n16\n1\n1\n0\n");
    std::ostringstream output;
    ConsoleMenu menu(commands, queries, flights, criteria, input, output);
    menu.run();
    EXPECT_EQ(queries.flight(7).type, "Test type");
    EXPECT_DOUBLE_EQ(queries.totalCost(TestCriterion{}), 42.0);
    EXPECT_NE(output.str().find("New flight"), std::string::npos);
    EXPECT_NE(output.str().find("New criterion"), std::string::npos);
    EXPECT_NE(output.str().find("Flight 7 | Test type"), std::string::npos);
    EXPECT_EQ(output.str().find("Error:"), std::string::npos);
    EXPECT_THROW(
        flights.add(
            "New flight",
            [](const FlightData& data) {
                return std::make_unique<TestFlight>(data);
            }
        ),
        std::invalid_argument
    );
    EXPECT_THROW(flights.create(10, (FlightData{1, 1, {}, "Kazan", 100.0})), std::out_of_range);
}

TEST_F(AviationTest, ConsoleHandlesInvalidInputAndEndOfInputWithoutChanges) {
    FlightRegistry flights;
    CriterionRegistry criteria;
    std::istringstream input("abc\n99\n1\n3\nA320\n0\n11\n-1\n18\n-2\n0\n");
    std::ostringstream output;
    ConsoleMenu menu(commands, queries, flights, criteria, input, output);
    EXPECT_NO_THROW(menu.run());
    EXPECT_NE(output.str().find("Error:"), std::string::npos);
    EXPECT_EQ(queries.aircraftList().size(), 2U);
    EXPECT_EQ(queries.count(all), 0U);
    std::istringstream truncated("1\n3\n");
    ConsoleMenu closed(commands, queries, flights, criteria, truncated, output);
    EXPECT_NO_THROW(closed.run());
    EXPECT_EQ(queries.aircraftList().size(), 2U);
    EXPECT_EQ(parseInt(" 42 "), 42);
    EXPECT_DOUBLE_EQ(parseDouble("1.5"), 1.5);
    EXPECT_THROW(parseInt("1x"), std::invalid_argument);
    EXPECT_THROW(parseInt("1.5"), std::invalid_argument);
    EXPECT_THROW(parseDouble("2 km"), std::invalid_argument);
    EXPECT_DOUBLE_EQ(parseDouble(" 1.5 "), 1.5);
    EXPECT_THROW(parseDouble("nan"), std::invalid_argument);
    EXPECT_THROW(parseDouble("inf"), std::invalid_argument);
}

TEST_F(AviationTest, ConsoleRunsCrudSearchStatisticsAndConditionalDeletion) {
    FlightRegistry flights;
    CriterionRegistry criteria;
    flights.add("Regular", [](const FlightData& data) {
        return std::make_unique<RegularFlight>(data);
    });
    criteria.add(
        "Destination",
        [](const std::vector<std::string>& values) {
            return std::make_unique<DestinationCriterion>(values.at(0));
        },
        {"Destination"}
    );
    std::istringstream input(
        "1\n3\nA350\n300\n"
        "2\n3\nA350-900\n320\n"
        "4\n3\n5\n"
        "6\n3\nNew Pilot\n"
        "7\n3\nUpdated Pilot\n"
        "9\n3\n10\n"
        "11\n1\n10\n3\n3\nOmsk\n1000\n"
        "12\n10\n3\n3\nKazan\n1500\n"
        "14\n10\n15\n"
        "16\n1\n1\nKazan\n"
        "17\n0\n18\n1\n0\n"
        "8\n3\n14\n10\n"
        "19\n1\n1\nKazan\n"
        "3\n3\n17\n0\n0\n"
    );
    std::ostringstream output;
    ConsoleMenu menu(commands, queries, flights, criteria, input, output);
    menu.run();
    const auto text = output.str();
    EXPECT_EQ(text.find("Error:"), std::string::npos) << text;
    EXPECT_NE(text.find("A350-900"), std::string::npos);
    EXPECT_NE(text.find("Updated Pilot"), std::string::npos);
    EXPECT_NE(text.find("Total operating cost: 150000"), std::string::npos);
    EXPECT_NE(text.find("Average distance: 1500"), std::string::npos);
    EXPECT_NE(text.find("pilot: unassigned"), std::string::npos);
    EXPECT_NE(text.find("Removed: 1"), std::string::npos);
    EXPECT_NE(text.find("Average distance: no data"), std::string::npos);
    EXPECT_EQ(queries.count(all), 0U);
    EXPECT_EQ(queries.aircraftList().size(), 2U);
    EXPECT_EQ(queries.pilotList().size(), 2U);
}

}
}
