#pragma once

#include <cstddef>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace lab06 {

struct Aircraft {
    int id;
    std::string model;
    int capacity;
};

struct Pilot {
    int id;
    std::string name;
};

struct FlightData {
    int id;
    int aircraftId;
    int pilotId = 0;
    std::string destination;
    double distanceKm;
};

class Flight {
public:
    explicit Flight(const FlightData& data);
    virtual ~Flight() = default;
    const FlightData& data() const;
    void update(const FlightData& data);
    virtual std::string type() const = 0;
    virtual double operatingCost() const = 0;

private:
    FlightData data_;
};

class RegularFlight final : public Flight {
public:
    explicit RegularFlight(const FlightData& data);
    std::string type() const override;
    double operatingCost() const override;
};

class CharterFlight final : public Flight {
public:
    explicit CharterFlight(const FlightData& data);
    std::string type() const override;
    double operatingCost() const override;
};

class FlightCriterion {
public:
    virtual ~FlightCriterion() = default;
    virtual bool matches(const Flight& flight) const = 0;
};

class AllCriterion final : public FlightCriterion {
public:
    bool matches(const Flight& flight) const override;
};

class DistanceCriterion final : public FlightCriterion {
public:
    DistanceCriterion(double minimum, double maximum);
    bool matches(const Flight& flight) const override;

private:
    double minimum_;
    double maximum_;
};

class DestinationCriterion final : public FlightCriterion {
public:
    explicit DestinationCriterion(std::string destination);
    bool matches(const Flight& flight) const override;

private:
    std::string destination_;
};

class AndCriterion final : public FlightCriterion {
public:
    explicit AndCriterion(std::vector<std::unique_ptr<FlightCriterion>> criteria);
    bool matches(const Flight& flight) const override;

private:
    std::vector<std::unique_ptr<FlightCriterion>> criteria_;
};

class AviationReader {
public:
    virtual ~AviationReader() = default;
    virtual const Aircraft* aircraft(int id) const = 0;
    virtual const Pilot* pilot(int id) const = 0;
    virtual const Flight* flight(int id) const = 0;
    virtual std::vector<Aircraft> aircraftList() const = 0;
    virtual std::vector<Pilot> pilotList() const = 0;
    virtual std::vector<const Flight*> flightList() const = 0;
};

class AviationWriter {
public:
    virtual ~AviationWriter() = default;
    virtual void insert(Aircraft aircraft) = 0;
    virtual void insert(Pilot pilot) = 0;
    virtual void insert(std::unique_ptr<Flight> flight) = 0;
    virtual void replace(Aircraft aircraft) = 0;
    virtual void replace(Pilot pilot) = 0;
    virtual void replace(FlightData flight) = 0;
    virtual void eraseAircraft(int id) = 0;
    virtual void erasePilot(int id) = 0;
    virtual void eraseFlight(int id) = 0;
};

class MemoryStore final : public AviationReader, public AviationWriter {
public:
    const Aircraft* aircraft(int id) const override;
    const Pilot* pilot(int id) const override;
    const Flight* flight(int id) const override;
    std::vector<Aircraft> aircraftList() const override;
    std::vector<Pilot> pilotList() const override;
    std::vector<const Flight*> flightList() const override;
    void insert(Aircraft aircraft) override;
    void insert(Pilot pilot) override;
    void insert(std::unique_ptr<Flight> flight) override;
    void replace(Aircraft aircraft) override;
    void replace(Pilot pilot) override;
    void replace(FlightData flight) override;
    void eraseAircraft(int id) override;
    void erasePilot(int id) override;
    void eraseFlight(int id) override;

private:
    std::map<int, Aircraft> aircraft_;
    std::map<int, Pilot> pilots_;
    std::map<int, std::unique_ptr<Flight>> flights_;
};

class AviationCommands {
public:
    AviationCommands(const AviationReader& reader, AviationWriter& writer);
    void addAircraft(Aircraft aircraft);
    void addPilot(Pilot pilot);
    void addFlight(std::unique_ptr<Flight> flight);
    void updateAircraft(Aircraft aircraft);
    void updatePilot(Pilot pilot);
    void updateFlight(FlightData flight);
    void removeAircraft(int id);
    void removePilot(int id);
    void removeFlight(int id);
    std::size_t removeFlights(const FlightCriterion& criterion);

private:
    void validateRelations(const FlightData& flight) const;
    const AviationReader& reader_;
    AviationWriter& writer_;
};

struct FlightView {
    FlightData data;
    std::string type;
    double operatingCost;
};

class AviationQueries {
public:
    explicit AviationQueries(const AviationReader& reader);
    Aircraft aircraft(int id) const;
    Pilot pilot(int id) const;
    FlightView flight(int id) const;
    std::vector<Aircraft> aircraftList() const;
    std::vector<Pilot> pilotList() const;
    std::vector<FlightView> select(const FlightCriterion& criterion) const;
    std::size_t count(const FlightCriterion& criterion) const;
    double totalCost(const FlightCriterion& criterion) const;
    bool averageDistance(const FlightCriterion& criterion, double& average) const;
    std::vector<FlightView> topByDistance(std::size_t limit, const FlightCriterion& criterion) const;

private:
    const AviationReader& reader_;
};

template <class Product, class Input>
class FactoryRegistry {
public:
    struct Entry {
        std::string name;
        std::vector<std::string> prompts;
        std::function<std::unique_ptr<Product>(const Input&)> create;
    };

    void add(
        std::string name,
        std::function<std::unique_ptr<Product>(const Input&)> creator,
        std::vector<std::string> prompts = {}
    );
    const std::vector<Entry>& entries() const;
    std::unique_ptr<Product> create(std::size_t index, const Input& input) const;

private:
    std::vector<Entry> entries_;
};

class FlightRegistry final : public FactoryRegistry<Flight, FlightData> {};
class CriterionRegistry final : public FactoryRegistry<FlightCriterion, std::vector<std::string>> {};

class ConsoleMenu {
public:
    ConsoleMenu(
        AviationCommands& commands,
        const AviationQueries& queries,
        const FlightRegistry& flights,
        const CriterionRegistry& criteria,
        std::istream& input,
        std::ostream& output
    );
    void run();

private:
    std::string read(const std::string& prompt);
    int readInt(const std::string& prompt);
    FlightData readFlight();
    std::unique_ptr<FlightCriterion> readCriterion();
    void print(const Aircraft& aircraft);
    void print(const Pilot& pilot);
    void print(const FlightView& flight);
    void execute(int operation);
    AviationCommands& commands_;
    const AviationQueries& queries_;
    const FlightRegistry& flights_;
    const CriterionRegistry& criteria_;
    std::istream& input_;
    std::ostream& output_;
};

int parseInt(const std::string& text);
double parseDouble(const std::string& text);

}
