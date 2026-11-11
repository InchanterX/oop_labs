#include "lab04/electronics.hpp"

#include <cmath>
#include <istream>
#include <numbers>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace lab04 {

Component::Component() : Component(50.0) {}

Resistor::Resistor() : Resistor(50.0, 100.0, 5.0) {}

Capacitor::Capacitor() : Capacitor(50.0, 0.0001, false) {}

Inductor::Inductor() : Inductor(50.0, 0.01, true) {}

Component::Component(double f) {
    setFrequency(f);
}

void Component::print(std::ostream& os) const {
    os << "f= " << f_ << " Hz ";
}

Component::operator double() const {
    return metric();
}

std::ostream& operator<<(std::ostream& os, const Component& component) {
    component.print(os);
    return os;
}

std::istream& operator>>(std::istream& is, Component& component) {
    component.read(is);
    return is;
}

double Component::f() const {
    return f_;
}

double Component::omega() const {
    return 2 * std::numbers::pi * f_;
}

void Component::setFrequency(double f) {
    if (!std::isfinite(f) or f <= 0) {
        throw std::invalid_argument("Frequency must be finite and positive");
    }
    if (!std::isfinite(2 * std::numbers::pi * f)) {
        throw std::invalid_argument("Angular frequency is too large");
    }
    f_ = f;
}

bool Component::readToken(std::istream& is, const char* expected) {
    std::string token;
    if (!(is >> token)) {
        return false;
    }
    if (token != expected) {
        is.setstate(std::ios::failbit);
        return false;
    }
    return true;
}

Resistor::Resistor(double f, double resistance, double tol) : Component(f), resistance_(resistance), tol_(tol) {
    if (!std::isfinite(resistance) or resistance < 0) {
        throw std::invalid_argument("Resistance must be finite and non-negative");
    }
    if (!std::isfinite(tol) or tol < 0 or tol > 100) {
        throw std::invalid_argument("Tolerance must be finite and between 0 and 100 percent");
    }
}

double Resistor::metric() const {
    return resistance_;
}

double Resistor::resistance() const {
    return resistance_;
}

double Resistor::tolerance() const {
    return tol_;
}

void Resistor::print(std::ostream& os) const {
    os << "Resistor: ";
    Component::print(os);
    os << "R= " << resistance_ << " Ohm tol= " << tol_ << " % metric= " << metric() << " Ohm";
}

void Resistor::read(std::istream& is) {
    double frequency, resistance, tol, printedMetric;
    if (!(readToken(is, "Resistor:") && readToken(is, "f=") && (is >> frequency) && readToken(is, "Hz") &&
          readToken(is, "R=") && (is >> resistance) && readToken(is, "Ohm") && readToken(is, "tol=") && (is >> tol) &&
          readToken(is, "%") && readToken(is, "metric=") && (is >> printedMetric) && readToken(is, "Ohm")))
    {
        return;
    }
    try {
        Resistor value(frequency, resistance, tol);
        *this = value;
    } catch (const std::invalid_argument&) {
        is.setstate(std::ios::failbit);
    }
}

std::unique_ptr<Component> Resistor::clone() const {
    return std::make_unique<Resistor>(*this);
}

Capacitor::Capacitor(double f, double capacity, bool polar) : Component(f), polar_(polar) {
    setCapacity(capacity);
}

double Capacitor::metric() const {
    return 1 / (omega() * capacity_);
}

double Capacitor::capacity() const {
    return capacity_;
}

void Capacitor::setCapacity(double capacity) {
    if (!std::isfinite(capacity) or capacity <= 0) {
        throw std::invalid_argument("Capacity must be finite and positive");
    }
    capacity_ = capacity;
}

bool Capacitor::isElectrolytic() const {
    return polar_;
}

void Capacitor::print(std::ostream& os) const {
    os << "Capacitor: ";
    Component::print(os);
    os << "C= " << capacity_ << " F polar= " << static_cast<int>(polar_) << " metric= " << metric() << " Ohm";
}

void Capacitor::read(std::istream& is) {
    double frequency, capacity, printedMetric;
    int polar;
    if (!(readToken(is, "Capacitor:") && readToken(is, "f=") && (is >> frequency) && readToken(is, "Hz") &&
          readToken(is, "C=") && (is >> capacity) && readToken(is, "F") && readToken(is, "polar=") && (is >> polar) &&
          readToken(is, "metric=") && (is >> printedMetric) && readToken(is, "Ohm")))
    {
        return;
    }
    try {
        Capacitor value(frequency, capacity, polar != 0);
        *this = value;
    } catch (const std::invalid_argument&) {
        is.setstate(std::ios::failbit);
    }
}

std::unique_ptr<Component> Capacitor::clone() const {
    return std::make_unique<Capacitor>(*this);
}

Inductor::Inductor(double f, double inductance, bool air_core)
    : Component(f), inductance_(inductance), air_core_(air_core) {
    if (!std::isfinite(inductance) or inductance <= 0) {
        throw std::invalid_argument("Inductance must be finite and positive");
    }
}

double Inductor::metric() const {
    return omega() * inductance_;
}

bool Inductor::isAirCore() const {
    return air_core_;
}

void Inductor::print(std::ostream& os) const {
    os << "Inductor: ";
    Component::print(os);
    os << "L= " << inductance_ << " H air_core= " << static_cast<int>(air_core_) << " metric= " << metric() << " Ohm";
}

void Inductor::read(std::istream& is) {
    double frequency, inductance, printedMetric;
    int air_core;
    if (!(readToken(is, "Inductor:") && readToken(is, "f=") && (is >> frequency) && readToken(is, "Hz") &&
          readToken(is, "L=") && (is >> inductance) && readToken(is, "H") && readToken(is, "air_core=") &&
          (is >> air_core) && readToken(is, "metric=") && (is >> printedMetric) && readToken(is, "Ohm")))
    {
        return;
    }
    try {
        Inductor value(frequency, inductance, air_core != 0);
        *this = value;
    } catch (const std::invalid_argument&) {
        is.setstate(std::ios::failbit);
    }
}

std::unique_ptr<Component> Inductor::clone() const {
    return std::make_unique<Inductor>(*this);
}

Collection::Collection() : data_(nullptr), size_(0), capacity_(0) {}

Collection::Collection(const Collection& other)
    : data_(new Component*[other.capacity_]), size_(0), capacity_(other.capacity_) {
    try {
        for (; size_ < other.size_; ++size_) {
            data_[size_] = (*other.data_[size_]).clone().release();
        }
    } catch (...) {
        for (std::size_t i = 0; i < size_; ++i) {
            delete data_[i];
        }
        delete[] data_;
        throw;
    }
}

Collection& Collection::operator=(const Collection& other) {
    if (this != &other) {
        Collection tmp(other);
        swap(tmp);
    }
    return *this;
}

Collection::Collection(Collection&& other) noexcept
    : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
}

Collection& Collection::operator=(Collection&& other) noexcept {
    if (this != &other) {
        Collection tmp(std::move(other));
        swap(tmp);
    }
    return *this;
}

Collection::~Collection() {
    for (std::size_t i = 0; i < size_; ++i) {
        delete data_[i];
    }
    delete[] data_;
}

void Collection::add(const Component& other) {
    auto copy = other.clone();
    if (capacity_ == size_) {
        reserve(capacity_ == 0 ? 1 : capacity_ * 2);
    }

    data_[size_] = copy.release();
    ++size_;
}

void Collection::remove(std::size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Collection index is out of range");
    }
    delete data_[index];
    for (std::size_t j = index + 1; j < size_; ++j) {
        data_[j - 1] = data_[j];
    }
    --size_;
    data_[size_] = nullptr;
}

std::size_t Collection::size() const {
    return size_;
}

Component& Collection::at(std::size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Collection index is out of range");
    }
    return *data_[index];
}

const Component& Collection::at(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Collection index is out of range");
    }
    return *data_[index];
}

double Collection::metrics() const {
    double metrics = 0;
    for (std::size_t i = 0; i < size_; ++i) {
        metrics += (*data_[i]).metric();
    }
    return metrics;
}

void Collection::swap(Collection& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void Collection::reserve(std::size_t new_capacity) {
    if (new_capacity <= capacity_) {
        return;
    }

    Component** new_data = new Component*[new_capacity];

    for (std::size_t i = 0; i < size_; ++i) {
        new_data[i] = data_[i];
    }

    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
}

Component::~Component() = default;

Resistor::~Resistor() = default;

Capacitor::~Capacitor() = default;

bool Component::operator==(const Component& other) const {
    constexpr double eps = 1e-6;
    return std::abs(metric() - other.metric()) < eps;
}

}
