#include "lab06/aviation.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <iterator>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace lab06 {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::invalid_argument(message);
    }
}

void validateText(const std::string& text) {
    require(text.find_first_not_of(" \t\r\n") != std::string::npos, "Text must not be empty");
}

bool nearlyEqual(double left, double right) {
    const double scale = std::max({1.0, std::abs(left), std::abs(right)});
    return std::abs(left - right) <= std::numeric_limits<double>::epsilon() * scale;
}

bool lessThan(double left, double right) {
    return left < right && !nearlyEqual(left, right);
}

void validate(const Aircraft& aircraft) {
    require(aircraft.id > 0, "Aircraft ID must be positive");
    validateText(aircraft.model);
    require(aircraft.capacity > 0, "Capacity must be positive");
}

void validate(const Pilot& pilot) {
    require(pilot.id > 0, "Pilot ID must be positive");
    validateText(pilot.name);
}

void validate(const FlightData& flight) {
    require(flight.id > 0 && flight.aircraftId > 0, "Flight and aircraft IDs must be positive");
    require(flight.pilotId >= 0, "Pilot ID must not be negative");
    validateText(flight.destination);
    require(
        std::isfinite(flight.distanceKm) && lessThan(0.0, flight.distanceKm) &&
            !lessThan(std::numeric_limits<double>::max() / 1000.0, flight.distanceKm),
        "Distance must be positive, finite and within the supported range"
    );
}

template <class T>
const T& existing(const T* item) {
    if (!item) {
        throw std::out_of_range("Record not found");
    }
    return *item;
}

FlightView view(const Flight& flight) {
    return {flight.data(), flight.type(), flight.operatingCost()};
}

void validateNumberEnd(const std::string& text, std::size_t position) {
    for (; position < text.size(); ++position) {
        require(std::isspace(static_cast<unsigned char>(text[position])) != 0, "Unexpected characters after number");
    }
}

}

int parseInt(const std::string& text) {
    std::size_t position = 0;
    const int value = std::stoi(text, &position);
    validateNumberEnd(text, position);
    return value;
}

double parseDouble(const std::string& text) {
    std::size_t position = 0;
    const double value = std::stod(text, &position);
    validateNumberEnd(text, position);
    require(std::isfinite(value), "Number must be finite");
    return value;
}

Flight::Flight(const FlightData& data) : data_(data) {
    validate(data_);
}

const FlightData& Flight::data() const {
    return data_;
}

void Flight::update(const FlightData& data) {
    validate(data);
    require(data.id == data_.id, "Flight ID cannot be changed");
    data_ = data;
}

RegularFlight::RegularFlight(const FlightData& data) : Flight(data) {}

std::string RegularFlight::type() const {
    return "Regular";
}

double RegularFlight::operatingCost() const {
    return data().distanceKm * 100.0;
}

CharterFlight::CharterFlight(const FlightData& data) : Flight(data) {}

std::string CharterFlight::type() const {
    return "Charter";
}

double CharterFlight::operatingCost() const {
    return 50'000.0 + data().distanceKm * 80.0;
}

bool AllCriterion::matches(const Flight&) const {
    return true;
}

DistanceCriterion::DistanceCriterion(double minimum, double maximum) : minimum_(minimum), maximum_(maximum) {
    require(
        std::isfinite(minimum) && std::isfinite(maximum) && !lessThan(minimum, 0.0) && !lessThan(maximum, minimum),
        "Invalid distance interval"
    );
}

bool DistanceCriterion::matches(const Flight& flight) const {
    return !lessThan(flight.data().distanceKm, minimum_) && !lessThan(maximum_, flight.data().distanceKm);
}

DestinationCriterion::DestinationCriterion(std::string destination) : destination_(std::move(destination)) {
    validateText(destination_);
}

bool DestinationCriterion::matches(const Flight& flight) const {
    return flight.data().destination == destination_;
}

AndCriterion::AndCriterion(std::vector<std::unique_ptr<FlightCriterion>> criteria) : criteria_(std::move(criteria)) {
    require(
        std::all_of(
            criteria_.begin(),
            criteria_.end(),
            [](const auto& criterion) {
                return criterion != nullptr;
            }
        ),
        "Empty criterion"
    );
}

bool AndCriterion::matches(const Flight& flight) const {
    return std::all_of(criteria_.begin(), criteria_.end(), [&flight](const auto& criterion) {
        return criterion->matches(flight);
    });
}

const Aircraft* MemoryStore::aircraft(int id) const {
    const auto aircraftPosition = aircraft_.find(id);
    if (aircraftPosition == aircraft_.end()) {
        return nullptr;
    }
    return &aircraftPosition->second;
}

const Pilot* MemoryStore::pilot(int id) const {
    const auto pilotPosition = pilots_.find(id);
    if (pilotPosition == pilots_.end()) {
        return nullptr;
    }
    return &pilotPosition->second;
}

const Flight* MemoryStore::flight(int id) const {
    const auto flightPosition = flights_.find(id);
    if (flightPosition == flights_.end()) {
        return nullptr;
    }
    return flightPosition->second.get();
}

std::vector<Aircraft> MemoryStore::aircraftList() const {
    std::vector<Aircraft> result;
    result.reserve(aircraft_.size());
    std::transform(aircraft_.begin(), aircraft_.end(), std::back_inserter(result), [](const auto& entry) {
        return entry.second;
    });
    return result;
}

std::vector<Pilot> MemoryStore::pilotList() const {
    std::vector<Pilot> result;
    result.reserve(pilots_.size());
    std::transform(pilots_.begin(), pilots_.end(), std::back_inserter(result), [](const auto& entry) {
        return entry.second;
    });
    return result;
}

std::vector<const Flight*> MemoryStore::flightList() const {
    std::vector<const Flight*> result;
    result.reserve(flights_.size());
    std::transform(flights_.begin(), flights_.end(), std::back_inserter(result), [](const auto& entry) {
        return entry.second.get();
    });
    return result;
}

void MemoryStore::insert(Aircraft aircraft) {
    validate(aircraft);
    const int id = aircraft.id;
    require(aircraft_.emplace(id, std::move(aircraft)).second, "Aircraft ID already exists");
}

void MemoryStore::insert(Pilot pilot) {
    validate(pilot);
    const int id = pilot.id;
    require(pilots_.emplace(id, std::move(pilot)).second, "Pilot ID already exists");
}

void MemoryStore::insert(std::unique_ptr<Flight> flight) {
    require(flight != nullptr, "Empty flight");
    const int id = flight->data().id;
    require(flights_.try_emplace(id, std::move(flight)).second, "Flight ID already exists");
}

void MemoryStore::replace(Aircraft aircraft) {
    validate(aircraft);
    aircraft_.at(aircraft.id) = std::move(aircraft);
}

void MemoryStore::replace(Pilot pilot) {
    validate(pilot);
    pilots_.at(pilot.id) = std::move(pilot);
}

void MemoryStore::replace(FlightData flight) {
    flights_.at(flight.id)->update(flight);
}

void MemoryStore::eraseAircraft(int id) {
    aircraft_.erase(id);
}

void MemoryStore::erasePilot(int id) {
    pilots_.erase(id);
}

void MemoryStore::eraseFlight(int id) {
    flights_.erase(id);
}

AviationCommands::AviationCommands(const AviationReader& reader, AviationWriter& writer)
    : reader_(reader), writer_(writer) {}

void AviationCommands::validateRelations(const FlightData& flight) const {
    validate(flight);
    existing(reader_.aircraft(flight.aircraftId));
    if (flight.pilotId) {
        existing(reader_.pilot(flight.pilotId));
    }
}

void AviationCommands::addAircraft(Aircraft aircraft) {
    validate(aircraft);
    require(!reader_.aircraft(aircraft.id), "Aircraft ID already exists");
    writer_.insert(std::move(aircraft));
}

void AviationCommands::addPilot(Pilot pilot) {
    validate(pilot);
    require(!reader_.pilot(pilot.id), "Pilot ID already exists");
    writer_.insert(std::move(pilot));
}

void AviationCommands::addFlight(std::unique_ptr<Flight> flight) {
    require(flight != nullptr, "Empty flight");
    validateRelations(flight->data());
    require(!reader_.flight(flight->data().id), "Flight ID already exists");
    writer_.insert(std::move(flight));
}

void AviationCommands::updateAircraft(Aircraft aircraft) {
    validate(aircraft);
    existing(reader_.aircraft(aircraft.id));
    writer_.replace(std::move(aircraft));
}

void AviationCommands::updatePilot(Pilot pilot) {
    validate(pilot);
    existing(reader_.pilot(pilot.id));
    writer_.replace(std::move(pilot));
}

void AviationCommands::updateFlight(FlightData flight) {
    existing(reader_.flight(flight.id));
    validateRelations(flight);
    writer_.replace(std::move(flight));
}

void AviationCommands::removeAircraft(int id) {
    existing(reader_.aircraft(id));
    const auto flights = reader_.flightList();
    if (std::any_of(
            flights.begin(),
            flights.end(),
            [id](const Flight* flight) {
                return flight->data().aircraftId == id;
            }
        ))
    {
        throw std::logic_error("Aircraft is referenced by flights");
    }
    writer_.eraseAircraft(id);
}

void AviationCommands::removePilot(int id) {
    existing(reader_.pilot(id));
    std::vector<FlightData> updates;
    for (const Flight* flight : reader_.flightList()) {
        if (flight->data().pilotId == id) {
            auto data = flight->data();
            data.pilotId = 0;
            updates.push_back(std::move(data));
        }
    }
    for (auto& data : updates) {
        writer_.replace(std::move(data));
    }
    writer_.erasePilot(id);
}

void AviationCommands::removeFlight(int id) {
    existing(reader_.flight(id));
    writer_.eraseFlight(id);
}

std::size_t AviationCommands::removeFlights(const FlightCriterion& criterion) {
    std::vector<int> ids;
    for (const Flight* flight : reader_.flightList()) {
        if (criterion.matches(*flight)) {
            ids.push_back(flight->data().id);
        }
    }
    for (int id : ids) {
        writer_.eraseFlight(id);
    }
    return ids.size();
}

AviationQueries::AviationQueries(const AviationReader& reader) : reader_(reader) {}

Aircraft AviationQueries::aircraft(int id) const {
    return existing(reader_.aircraft(id));
}

Pilot AviationQueries::pilot(int id) const {
    return existing(reader_.pilot(id));
}

FlightView AviationQueries::flight(int id) const {
    return view(existing(reader_.flight(id)));
}

std::vector<Aircraft> AviationQueries::aircraftList() const {
    return reader_.aircraftList();
}

std::vector<Pilot> AviationQueries::pilotList() const {
    return reader_.pilotList();
}

std::vector<FlightView> AviationQueries::select(const FlightCriterion& criterion) const {
    const auto flights = reader_.flightList();
    std::vector<const Flight*> selected;
    std::copy_if(flights.begin(), flights.end(), std::back_inserter(selected), [&criterion](const Flight* flight) {
        return criterion.matches(*flight);
    });
    std::vector<FlightView> result;
    result.reserve(selected.size());
    std::transform(selected.begin(), selected.end(), std::back_inserter(result), [](const Flight* flight) {
        return view(*flight);
    });
    return result;
}

std::size_t AviationQueries::count(const FlightCriterion& criterion) const {
    const auto flights = reader_.flightList();
    return static_cast<std::size_t>(std::count_if(flights.begin(), flights.end(), [&criterion](const Flight* flight) {
        return criterion.matches(*flight);
    }));
}

double AviationQueries::totalCost(const FlightCriterion& criterion) const {
    const auto selected = select(criterion);
    return std::accumulate(selected.begin(), selected.end(), 0.0, [](double sum, const FlightView& flight) {
        return sum + flight.operatingCost;
    });
}

bool AviationQueries::averageDistance(const FlightCriterion& criterion, double& average) const {
    const auto selected = select(criterion);
    if (selected.empty()) {
        average = 0.0;
        return false;
    }
    const double size = static_cast<double>(selected.size());
    average = std::accumulate(selected.begin(), selected.end(), 0.0, [size](double sum, const FlightView& flight) {
        return sum + flight.data.distanceKm / size;
    });
    return true;
}

std::vector<FlightView> AviationQueries::topByDistance(std::size_t limit, const FlightCriterion& criterion) const {
    auto result = select(criterion);
    const auto size = std::min(limit, result.size());
    std::partial_sort(
        result.begin(),
        result.begin() + static_cast<std::ptrdiff_t>(size),
        result.end(),
        [](const FlightView& left, const FlightView& right) {
            if (left.data.distanceKm != right.data.distanceKm) {
                return left.data.distanceKm > right.data.distanceKm;
            }
            return left.data.id < right.data.id;
        }
    );
    result.resize(size);
    return result;
}

template <class Product, class Input>
void FactoryRegistry<Product, Input>::add(
    std::string name,
    std::function<std::unique_ptr<Product>(const Input&)> creator,
    std::vector<std::string> prompts
) {
    require(!name.empty() && static_cast<bool>(creator), "Invalid factory");
    for (const auto& entry : entries_) {
        require(entry.name != name, "Factory already registered");
    }
    entries_.push_back({std::move(name), std::move(prompts), std::move(creator)});
}

template <class Product, class Input>
const std::vector<typename FactoryRegistry<Product, Input>::Entry>& FactoryRegistry<Product, Input>::entries() const {
    return entries_;
}

template <class Product, class Input>
std::unique_ptr<Product> FactoryRegistry<Product, Input>::create(std::size_t index, const Input& input) const {
    auto product = entries_.at(index).create(input);
    if (!product) {
        throw std::logic_error("Factory returned an empty object");
    }
    return product;
}

template class FactoryRegistry<Flight, FlightData>;
template class FactoryRegistry<FlightCriterion, std::vector<std::string>>;

ConsoleMenu::ConsoleMenu(
    AviationCommands& commands,
    const AviationQueries& queries,
    const FlightRegistry& flights,
    const CriterionRegistry& criteria,
    std::istream& input,
    std::ostream& output
)
    : commands_(commands), queries_(queries), flights_(flights), criteria_(criteria), input_(input), output_(output) {}

std::string ConsoleMenu::read(const std::string& prompt) {
    output_ << prompt << ": ";
    std::string line;
    if (!std::getline(input_, line)) {
        throw std::runtime_error("Input closed");
    }
    return line;
}

int ConsoleMenu::readInt(const std::string& prompt) {
    return parseInt(read(prompt));
}

FlightData ConsoleMenu::readFlight() {
    FlightData data{};
    data.id = readInt("Flight ID");
    data.aircraftId = readInt("Aircraft ID");
    const int pilot = readInt("Pilot ID (0 = unassigned)");
    if (pilot != 0) {
        data.pilotId = pilot;
    }
    data.destination = read("Destination");
    data.distanceKm = parseDouble(read("Distance, km"));
    return data;
}

std::unique_ptr<FlightCriterion> ConsoleMenu::readCriterion() {
    const int count = readInt("Number of conditions (0 = all; combined with AND)");
    require(count >= 0, "Condition count must not be negative");
    std::vector<std::unique_ptr<FlightCriterion>> selected;
    for (int conditionIndex = 0; conditionIndex < count; ++conditionIndex) {
        for (std::size_t criterionIndex = 0; criterionIndex < criteria_.entries().size(); ++criterionIndex) {
            output_ << criterionIndex + 1 << ". " << criteria_.entries()[criterionIndex].name << '\n';
        }
        const int choice = readInt("Criterion");
        require(choice > 0, "Invalid criterion number");
        const auto index = static_cast<std::size_t>(choice - 1);
        const auto& entry = criteria_.entries().at(index);
        std::vector<std::string> arguments;
        for (const auto& prompt : entry.prompts) {
            arguments.push_back(read(prompt));
        }
        selected.push_back(criteria_.create(index, arguments));
    }
    return std::make_unique<AndCriterion>(std::move(selected));
}

void ConsoleMenu::print(const Aircraft& aircraft) {
    output_ << "Aircraft " << aircraft.id << " | " << aircraft.model << " | seats: " << aircraft.capacity << '\n';
}

void ConsoleMenu::print(const Pilot& pilot) {
    output_ << "Pilot " << pilot.id << " | " << pilot.name << '\n';
}

void ConsoleMenu::print(const FlightView& flight) {
    output_ << "Flight " << flight.data.id << " | " << flight.type << " | " << flight.data.destination << " | "
            << flight.data.distanceKm << " km | aircraft: " << flight.data.aircraftId << " | pilot: ";
    if (flight.data.pilotId) {
        output_ << flight.data.pilotId;
    } else {
        output_ << "unassigned";
    }
    output_ << " | cost: " << flight.operatingCost << '\n';
}

void ConsoleMenu::execute(int operation) {
    switch (operation) {
        case 1:
        case 2: {
            const int id = readInt("Aircraft ID");
            const auto model = read("Model");
            const int capacity = readInt("Capacity");
            Aircraft aircraft{id, model, capacity};
            if (operation == 1) {
                commands_.addAircraft(std::move(aircraft));
            } else {
                commands_.updateAircraft(std::move(aircraft));
            }
            break;
        }
        case 3:
            commands_.removeAircraft(readInt("Aircraft ID"));
            break;
        case 4:
            print(queries_.aircraft(readInt("Aircraft ID")));
            return;
        case 5: {
            const auto items = queries_.aircraftList();
            std::for_each(items.begin(), items.end(), [this](const Aircraft& item) {
                print(item);
            });
            output_ << "Records: " << items.size() << '\n';
            return;
        }
        case 6:
        case 7: {
            const int id = readInt("Pilot ID");
            Pilot pilot{id, read("Name")};
            if (operation == 6) {
                commands_.addPilot(std::move(pilot));
            } else {
                commands_.updatePilot(std::move(pilot));
            }
            break;
        }
        case 8:
            commands_.removePilot(readInt("Pilot ID"));
            break;
        case 9:
            print(queries_.pilot(readInt("Pilot ID")));
            return;
        case 10: {
            const auto items = queries_.pilotList();
            std::for_each(items.begin(), items.end(), [this](const Pilot& item) {
                print(item);
            });
            output_ << "Records: " << items.size() << '\n';
            return;
        }
        case 11: {
            for (std::size_t flightTypeIndex = 0; flightTypeIndex < flights_.entries().size(); ++flightTypeIndex) {
                output_ << flightTypeIndex + 1 << ". " << flights_.entries()[flightTypeIndex].name << '\n';
            }
            const int choice = readInt("Flight type");
            require(choice > 0, "Invalid flight type number");
            const auto index = static_cast<std::size_t>(choice - 1);
            require(index < flights_.entries().size(), "Invalid flight type number");
            commands_.addFlight(flights_.create(index, readFlight()));
            break;
        }
        case 12:
            commands_.updateFlight(readFlight());
            break;
        case 13:
            commands_.removeFlight(readInt("Flight ID"));
            break;
        case 14:
            print(queries_.flight(readInt("Flight ID")));
            return;
        case 15: {
            const auto items = queries_.select(AllCriterion{});
            std::for_each(items.begin(), items.end(), [this](const FlightView& item) {
                print(item);
            });
            output_ << "Records: " << items.size() << '\n';
            return;
        }
        case 16: {
            const auto criterion = readCriterion();
            const auto items = queries_.select(*criterion);
            std::for_each(items.begin(), items.end(), [this](const FlightView& item) {
                print(item);
            });
            output_ << "Records: " << items.size() << '\n';
            return;
        }
        case 17: {
            const auto criterion = readCriterion();
            output_ << "Count: " << queries_.count(*criterion) << '\n';
            output_ << "Total operating cost: " << queries_.totalCost(*criterion) << '\n';
            double average = 0.0;
            if (queries_.averageDistance(*criterion, average)) {
                output_ << "Average distance: " << average << " km\n";
            } else {
                output_ << "Average distance: no data\n";
            }
            return;
        }
        case 18: {
            const int limit = readInt("N");
            require(limit >= 0, "N must not be negative");
            const auto criterion = readCriterion();
            const auto items = queries_.topByDistance(static_cast<std::size_t>(limit), *criterion);
            std::for_each(items.begin(), items.end(), [this](const FlightView& item) {
                print(item);
            });
            output_ << "Records: " << items.size() << '\n';
            return;
        }
        case 19: {
            const auto criterion = readCriterion();
            const auto removed = commands_.removeFlights(*criterion);
            output_ << "Removed: " << removed << '\n';
            return;
        }
        default:
            throw std::invalid_argument("Unknown operation");
    }
    output_ << "Done\n";
}

void ConsoleMenu::run() {
    output_
        << "Aviation, variant 13\n"
           "Cost model: Regular = distance * 100; Charter = 50000 + distance * 80.\n"
           "Distances in km; costs in conventional units; destination matching is exact.\n";
    while (input_) {
        output_
            << "\n1 Add aircraft   2 Update aircraft   3 Remove aircraft   4 Find aircraft   5 List aircraft\n"
               "6 Add pilot      7 Update pilot      8 Remove pilot      9 Find pilot     10 List pilots\n"
               "11 Add flight   12 Update flight    13 Remove flight    14 Find flight    15 List flights\n"
               "16 Select flights   17 Statistics   18 Top-N by distance   19 Remove by conditions\n"
               "0 Exit\n";
        try {
            const int operation = readInt("Operation");
            if (operation == 0) {
                return;
            }
            execute(operation);
        } catch (const std::exception& error) {
            if (!input_) {
                return;
            }
            output_ << "Error: " << error.what() << '\n';
        }
    }
}

}
