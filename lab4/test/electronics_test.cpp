#include "lab04/electronics.hpp"

#include <iomanip>
#include <limits>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace lab04 {
namespace {

std::string ToStr(const Component& value) {
    std::ostringstream out;
    out << std::setprecision(17) << value;
    return out.str();
}

Collection MakeCollection() {
    Collection result;
    result.add(Resistor(50.0, 100.0, 5.0));
    result.add(Capacitor(50.0, 0.0001, true));
    result.add(Inductor(50.0, 0.01, true));
    return result;
}

class Tracked : public Resistor {
public:
    static int alive;
    static int budget;

    Tracked() {
        ++alive;
    }

    Tracked(const Tracked& other) : Resistor(other) {
        ++alive;
    }

    ~Tracked() override {
        --alive;
    }

    std::unique_ptr<Component> clone() const override {
        if (budget == 0) {
            throw std::runtime_error("Clone failed");
        }
        if (budget > 0) {
            --budget;
        }
        return std::make_unique<Tracked>(*this);
    }
};

int Tracked::alive = 0;
int Tracked::budget = -1;

TEST(ComponentTest, AbstractWithVirtualDestructor) {
    EXPECT_TRUE(std::is_abstract_v<Component>);
    EXPECT_TRUE(std::has_virtual_destructor_v<Component>);
}

TEST(ComponentTest, FrequencyAndOmega) {
    Capacitor value;
    EXPECT_DOUBLE_EQ(value.f(), 50.0);
    EXPECT_NEAR(value.omega(), 314.1592653589793, 1e-12);
    const double before = value.metric();
    value.setFrequency(100.0);
    EXPECT_DOUBLE_EQ(value.f(), 100.0);
    EXPECT_NEAR(value.omega(), 628.3185307179586, 1e-12);
    EXPECT_NEAR(value.metric(), before / 2, 1e-12);
}

TEST(ComponentTest, InvalidFrequencyPreservesState) {
    Resistor value;
    const double invalid[]{
        0.0,
        -1.0,
        std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::max()
    };
    for (double f : invalid) {
        EXPECT_THROW(value.setFrequency(f), std::invalid_argument);
        EXPECT_DOUBLE_EQ(value.f(), 50.0);
        EXPECT_THROW(Resistor(f, 100.0, 5.0), std::invalid_argument);
    }
}

TEST(ComponentTest, EqualityWithPrecisionAndAcrossTypes) {
    const Resistor value(50.0, 100.0, 5.0);
    EXPECT_TRUE(value == Resistor(50.0, 100.0 + 0.5e-6, 10.0));
    EXPECT_FALSE(value == Resistor(50.0, 100.0 + 2e-6, 5.0));
    const Inductor inductor(50.0, 100.0 / (100.0 * std::numbers::pi), false);
    EXPECT_TRUE(value == inductor);
}

TEST(ComponentTest, ConversionReturnsMetric) {
    Collection values = MakeCollection();
    for (std::size_t i = 0; i < values.size(); ++i) {
        const Component& value = values.at(i);
        EXPECT_DOUBLE_EQ(static_cast<double>(value), value.metric());
    }
}

TEST(ComponentTest, DynamicCastSuccessAndFailure) {
    Collection values = MakeCollection();
    EXPECT_NE(dynamic_cast<Resistor*>(&values.at(0)), nullptr);
    EXPECT_NE(dynamic_cast<Capacitor*>(&values.at(1)), nullptr);
    EXPECT_NE(dynamic_cast<Inductor*>(&values.at(2)), nullptr);
    EXPECT_EQ(dynamic_cast<Capacitor*>(&values.at(0)), nullptr);
    EXPECT_EQ(dynamic_cast<Inductor*>(&values.at(1)), nullptr);
    EXPECT_EQ(dynamic_cast<Resistor*>(&values.at(2)), nullptr);
}

TEST(ResistorTest, DefaultAndParameters) {
    const Resistor initial;
    EXPECT_DOUBLE_EQ(initial.f(), 50.0);
    EXPECT_DOUBLE_EQ(initial.resistance(), 100.0);
    EXPECT_DOUBLE_EQ(initial.tolerance(), 5.0);
    const Resistor value(60.0, 220.0, 1.0);
    EXPECT_DOUBLE_EQ(value.f(), 60.0);
    EXPECT_DOUBLE_EQ(value.resistance(), 220.0);
    EXPECT_DOUBLE_EQ(value.metric(), 220.0);
    EXPECT_DOUBLE_EQ(value.tolerance(), 1.0);
    EXPECT_DOUBLE_EQ(Resistor(50.0, 0.0, 0.0).metric(), 0.0);
    EXPECT_DOUBLE_EQ(Resistor(50.0, 1.0, 100.0).tolerance(), 100.0);
}

TEST(ResistorTest, InvalidParameters) {
    EXPECT_THROW(Resistor(50.0, -1.0, 5.0), std::invalid_argument);
    EXPECT_THROW(Resistor(50.0, std::numeric_limits<double>::infinity(), 5.0), std::invalid_argument);
    EXPECT_THROW(Resistor(50.0, 1.0, -1.0), std::invalid_argument);
    EXPECT_THROW(Resistor(50.0, 1.0, 101.0), std::invalid_argument);
    EXPECT_THROW(Resistor(50.0, 1.0, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}

TEST(ResistorTest, ClonePreservesTypeAndIsIndependent) {
    const Resistor original(50.0, 220.0, 1.0);
    auto copy = original.clone();
    const auto* value = dynamic_cast<const Resistor*>(copy.get());
    ASSERT_NE(value, nullptr);
    EXPECT_NE(copy.get(), &original);
    EXPECT_DOUBLE_EQ((*value).resistance(), 220.0);
    EXPECT_DOUBLE_EQ((*value).tolerance(), 1.0);
    (*copy).setFrequency(100.0);
    EXPECT_DOUBLE_EQ(original.f(), 50.0);
}

TEST(CapacitorTest, DefaultParametersAndMetric) {
    const Capacitor initial;
    EXPECT_DOUBLE_EQ(initial.capacity(), 0.0001);
    EXPECT_FALSE(initial.isElectrolytic());
    const Capacitor value(50.0, 0.0001, true);
    EXPECT_TRUE(value.isElectrolytic());
    EXPECT_NEAR(value.metric(), 31.83098861837907, 1e-12);
}

TEST(CapacitorTest, SetCapacity) {
    Capacitor value;
    const double before = value.metric();
    value.setCapacity(0.0002);
    EXPECT_DOUBLE_EQ(value.capacity(), 0.0002);
    EXPECT_NEAR(value.metric(), before / 2, 1e-12);
}

TEST(CapacitorTest, InvalidCapacityPreservesState) {
    Capacitor value;
    const double
        invalid[]{0.0, -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()};
    for (double capacity : invalid) {
        EXPECT_THROW(value.setCapacity(capacity), std::invalid_argument);
        EXPECT_DOUBLE_EQ(value.capacity(), 0.0001);
        EXPECT_THROW(Capacitor(50.0, capacity, true), std::invalid_argument);
    }
}

TEST(CapacitorTest, ClonePreservesTypeAndIsIndependent) {
    const Capacitor original(50.0, 0.0002, true);
    auto copy = original.clone();
    auto* value = dynamic_cast<Capacitor*>(copy.get());
    ASSERT_NE(value, nullptr);
    EXPECT_TRUE((*value).isElectrolytic());
    EXPECT_DOUBLE_EQ((*value).capacity(), original.capacity());
    (*value).setCapacity(0.0003);
    EXPECT_DOUBLE_EQ(original.capacity(), 0.0002);
}

TEST(InductorTest, DefaultParametersAndMetric) {
    const Inductor initial;
    EXPECT_TRUE(initial.isAirCore());
    EXPECT_NEAR(initial.metric(), 3.141592653589793, 1e-12);
    const Inductor value(100.0, 0.02, false);
    EXPECT_FALSE(value.isAirCore());
    EXPECT_NEAR(value.metric(), 12.566370614359172, 1e-12);
}

TEST(InductorTest, InvalidInductance) {
    const double
        invalid[]{0.0, -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()};
    for (double inductance : invalid) {
        EXPECT_THROW(Inductor(50.0, inductance, true), std::invalid_argument);
    }
}

TEST(InductorTest, ClonePreservesTypeAndIsIndependent) {
    const Inductor original(50.0, 0.02, false);
    auto copy = original.clone();
    const auto* value = dynamic_cast<const Inductor*>(copy.get());
    ASSERT_NE(value, nullptr);
    EXPECT_FALSE((*value).isAirCore());
    EXPECT_DOUBLE_EQ((*value).metric(), original.metric());
    (*copy).setFrequency(100.0);
    EXPECT_NEAR((*copy).metric(), original.metric() * 2, 1e-12);
    EXPECT_DOUBLE_EQ(original.f(), 50.0);
}

TEST(StreamTest, OutputContainsTypeFieldsUnitsAndMetric) {
    EXPECT_EQ(ToStr(Resistor()), "Resistor: f= 50 Hz R= 100 Ohm tol= 5 % metric= 100 Ohm");
    const std::string capacitor = ToStr(Capacitor());
    EXPECT_NE(capacitor.find("Capacitor:"), std::string::npos);
    EXPECT_NE(capacitor.find(" F polar= 0 metric= "), std::string::npos);
    const std::string inductor = ToStr(Inductor());
    EXPECT_NE(inductor.find("Inductor: f= 50 Hz L= "), std::string::npos);
    EXPECT_NE(inductor.find(" H air_core= 1 metric= "), std::string::npos);
    std::ostringstream out;
    Resistor value;
    value.Component::print(out);
    EXPECT_EQ(out.str(), "f= 50 Hz ");
}

TEST(StreamTest, RoundTripAllTypes) {
    Collection source = MakeCollection();
    Collection target;
    target.add(Resistor());
    target.add(Capacitor());
    target.add(Inductor());
    for (std::size_t i = 0; i < source.size(); ++i) {
        source.at(i).setFrequency(75.0);
        std::istringstream in(ToStr(source.at(i)));
        in >> target.at(i);
        ASSERT_FALSE(in.fail());
        EXPECT_EQ(ToStr(target.at(i)), ToStr(source.at(i)));
    }
}

TEST(StreamTest, InputNormalizesFlags) {
    Capacitor capacitor;
    std::istringstream first("Capacitor: f= 60 Hz C= 0.002 F polar= -2 metric= 0 Ohm");
    capacitor.read(first);
    ASSERT_FALSE(first.fail());
    EXPECT_TRUE(capacitor.isElectrolytic());
    EXPECT_DOUBLE_EQ(capacitor.capacity(), 0.002);
    Inductor inductor;
    std::istringstream second("Inductor: f= 60 Hz L= 0.2 H air_core= 0 metric= 0 Ohm");
    second >> inductor;
    ASSERT_FALSE(second.fail());
    EXPECT_FALSE(inductor.isAirCore());
    EXPECT_NEAR(inductor.metric(), 75.39822368615503, 1e-12);
}

TEST(StreamTest, InvalidValuesPreserveObjects) {
    Resistor resistor;
    Capacitor capacitor;
    Inductor inductor;
    std::istringstream first("Resistor: f= 50 Hz R= -1 Ohm tol= 5 % metric= 0 Ohm");
    std::istringstream second("Capacitor: f= 50 Hz C= 0 F polar= 1 metric= 0 Ohm");
    std::istringstream third("Inductor: f= 0 Hz L= 0.01 H air_core= 1 metric= 0 Ohm");
    first >> resistor;
    second >> capacitor;
    third >> inductor;
    EXPECT_TRUE(first.fail());
    EXPECT_TRUE(second.fail());
    EXPECT_TRUE(third.fail());
    EXPECT_EQ(ToStr(resistor), ToStr(Resistor()));
    EXPECT_EQ(ToStr(capacitor), ToStr(Capacitor()));
    EXPECT_EQ(ToStr(inductor), ToStr(Inductor()));
}

TEST(StreamTest, MalformedInputPreservesObjects) {
    Collection values = MakeCollection();
    for (std::size_t i = 0; i < values.size(); ++i) {
        const std::string before = ToStr(values.at(i));
        for (const std::string& text : {std::string("Wrong:"), before.substr(0, before.size() / 2)}) {
            std::istringstream in(text);
            in >> values.at(i);
            EXPECT_TRUE(in.fail());
            EXPECT_EQ(ToStr(values.at(i)), before);
        }
    }
}

TEST(CollectionTest, DefaultIsEmpty) {
    const Collection values;
    EXPECT_EQ(values.size(), 0u);
    EXPECT_DOUBLE_EQ(values.metrics(), 0.0);
    EXPECT_THROW(values.at(0), std::out_of_range);
}

TEST(CollectionTest, AddClonesAndGrows) {
    Collection values;
    Resistor original;
    for (int i = 0; i < 20; ++i) {
        values.add(original);
    }
    EXPECT_EQ(values.size(), 20u);
    EXPECT_DOUBLE_EQ(values.metrics(), 2000.0);
    EXPECT_NE(&values.at(0), &original);
    original.setFrequency(100.0);
    EXPECT_DOUBLE_EQ(values.at(0).f(), 50.0);
    values.add(values.at(0));
    EXPECT_EQ(values.size(), 21u);
}

TEST(CollectionTest, AtMutableAndConst) {
    Collection values = MakeCollection();
    values.at(1).setFrequency(100.0);
    const Collection& view = values;
    EXPECT_EQ(&values.at(1), &view.at(1));
    EXPECT_DOUBLE_EQ(view.at(1).f(), 100.0);
    EXPECT_THROW(values.at(values.size()), std::out_of_range);
    EXPECT_THROW(view.at(std::numeric_limits<std::size_t>::max()), std::out_of_range);
}

TEST(CollectionTest, SumOfDifferentTypes) {
    const Collection values = MakeCollection();
    EXPECT_NEAR(values.metrics(), 134.97258127196886, 1e-12);
}

TEST(CollectionTest, RemoveMiddleFirstLastAndReuse) {
    Collection values = MakeCollection();
    values.remove(1);
    EXPECT_EQ(values.size(), 2u);
    EXPECT_NE(dynamic_cast<Inductor*>(&values.at(1)), nullptr);
    values.remove(0);
    EXPECT_NE(dynamic_cast<Inductor*>(&values.at(0)), nullptr);
    values.remove(0);
    EXPECT_EQ(values.size(), 0u);
    EXPECT_DOUBLE_EQ(values.metrics(), 0.0);
    values.add(Resistor());
    EXPECT_DOUBLE_EQ(values.metrics(), 100.0);
}

TEST(CollectionTest, RemoveInvalidIndexPreservesState) {
    Collection values = MakeCollection();
    EXPECT_THROW(values.remove(3), std::out_of_range);
    EXPECT_THROW(values.remove(std::numeric_limits<std::size_t>::max()), std::out_of_range);
    EXPECT_EQ(values.size(), 3u);
    Collection empty;
    EXPECT_THROW(empty.remove(0), std::out_of_range);
}

TEST(CollectionTest, CopyConstructorIsDeep) {
    const Collection original = MakeCollection();
    Collection copy(original);
    ASSERT_EQ(copy.size(), original.size());
    for (std::size_t i = 0; i < copy.size(); ++i) {
        EXPECT_NE(&copy.at(i), &original.at(i));
        EXPECT_EQ(ToStr(copy.at(i)), ToStr(original.at(i)));
    }
    copy.at(1).setFrequency(100.0);
    copy.remove(0);
    EXPECT_EQ(original.size(), 3u);
    EXPECT_DOUBLE_EQ(original.at(1).f(), 50.0);
    Collection empty;
    Collection emptyCopy(empty);
    emptyCopy.add(Resistor());
    EXPECT_EQ(empty.size(), 0u);
}

TEST(CollectionTest, CopyAssignmentAndSelfAssignment) {
    const Collection original = MakeCollection();
    Collection copy;
    copy.add(Resistor());
    EXPECT_EQ(&(copy = original), &copy);
    EXPECT_EQ(copy.size(), 3u);
    EXPECT_NE(&copy.at(0), &original.at(0));
    const Collection& alias = copy;
    copy = alias;
    EXPECT_EQ(copy.size(), 3u);
    copy = Collection();
    EXPECT_EQ(copy.size(), 0u);
}

TEST(CollectionTest, MoveConstructorAndSourceReuse) {
    Collection source = MakeCollection();
    const Component* address = &source.at(0);
    Collection moved(std::move(source));
    EXPECT_EQ(&moved.at(0), address);
    EXPECT_EQ(moved.size(), 3u);
    EXPECT_EQ(source.size(), 0u);
    EXPECT_DOUBLE_EQ(source.metrics(), 0.0);
    source.add(Resistor());
    EXPECT_EQ(source.size(), 1u);
    Collection empty;
    Collection movedEmpty(std::move(empty));
    EXPECT_EQ(movedEmpty.size(), 0u);
}

TEST(CollectionTest, MoveAssignmentAndSelfMove) {
    Collection source = MakeCollection();
    const Component* address = &source.at(0);
    Collection moved;
    moved.add(Resistor());
    EXPECT_EQ(&(moved = std::move(source)), &moved);
    EXPECT_EQ(&moved.at(0), address);
    EXPECT_EQ(source.size(), 0u);
    Collection& alias = moved;
    moved = std::move(alias);
    EXPECT_EQ(moved.size(), 3u);
    moved = Collection();
    EXPECT_EQ(moved.size(), 0u);
}

TEST(CollectionTest, DestructionThroughBasePointer) {
    EXPECT_EQ(Tracked::alive, 0);
    {
        std::unique_ptr<Component> value = std::make_unique<Tracked>();
        EXPECT_EQ(Tracked::alive, 1);
    }
    EXPECT_EQ(Tracked::alive, 0);
    {
        Tracked value;
        Collection values;
        values.add(value);
        values.add(value);
        EXPECT_EQ(Tracked::alive, 3);
        values.remove(0);
        EXPECT_EQ(Tracked::alive, 2);
    }
    EXPECT_EQ(Tracked::alive, 0);
}

TEST(CollectionTest, CloneFailureCleansPartialCopy) {
    {
        Tracked value;
        Collection original;
        original.add(value);
        original.add(value);
        Tracked::budget = 1;
        EXPECT_THROW({ Collection copy(original); }, std::runtime_error);
        EXPECT_EQ(Tracked::alive, 3);
        Tracked::budget = -1;
    }
    EXPECT_EQ(Tracked::alive, 0);
}

TEST(CollectionTest, CloneFailurePreservesAddAndAssignment) {
    {
        Tracked value;
        Collection original;
        original.add(value);
        Collection target;
        target.add(Resistor(50.0, 220.0, 1.0));
        Tracked::budget = 0;
        EXPECT_THROW(target.add(value), std::runtime_error);
        EXPECT_THROW(target = original, std::runtime_error);
        EXPECT_EQ(target.size(), 1u);
        EXPECT_DOUBLE_EQ(target.metrics(), 220.0);
        EXPECT_EQ(Tracked::alive, 2);
        Tracked::budget = -1;
    }
    EXPECT_EQ(Tracked::alive, 0);
}

}
}
