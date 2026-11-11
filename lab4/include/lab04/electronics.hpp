#pragma once
#include <cstddef>
#include <iosfwd>
#include <memory>

namespace lab04 {

class Component {
public:
    Component();

    explicit Component(double f);

    virtual double metric() const = 0;

    virtual void print(std::ostream& os) const;

    virtual void read(std::istream& is) = 0;

    explicit operator double() const;

    virtual ~Component();

    virtual std::unique_ptr<Component> clone() const = 0;

    friend std::ostream& operator<<(std::ostream& os, const Component& component);

    friend std::istream& operator>>(std::istream& is, Component& component);

    bool operator==(const Component& other) const;

    double f() const;

    double omega() const;

    void setFrequency(double f);

protected:
    static bool readToken(std::istream& is, const char* expected);

private:
    double f_;
};

class Resistor : public Component {
public:
    Resistor();

    Resistor(double f, double resistance, double tol);

    double metric() const override;

    double resistance() const;

    double tolerance() const;

    void print(std::ostream& os) const override;

    void read(std::istream& is) override;

    virtual ~Resistor();

    std::unique_ptr<Component> clone() const override;

private:
    double resistance_;
    double tol_;
};

class Capacitor : public Component {
public:
    Capacitor();

    Capacitor(double f, double capacity, bool polar);

    double metric() const override;

    double capacity() const;

    void setCapacity(double capacity);

    bool isElectrolytic() const;

    void print(std::ostream& os) const override;

    void read(std::istream& is) override;

    virtual ~Capacitor();

    std::unique_ptr<Component> clone() const override;

private:
    double capacity_;
    bool polar_;
};

class Inductor : public Component {
public:
    Inductor();

    Inductor(double f, double inductance, bool air_core);

    double metric() const override;

    bool isAirCore() const;

    void print(std::ostream& os) const override;

    void read(std::istream& is) override;

    std::unique_ptr<Component> clone() const override;

private:
    double inductance_;
    bool air_core_;
};

class Collection {
public:
    Collection();

    Collection(const Collection& other);

    Collection& operator=(const Collection& other);

    Collection(Collection&& other) noexcept;

    Collection& operator=(Collection&& other) noexcept;

    ~Collection();

    void add(const Component& other);

    void remove(std::size_t index);

    std::size_t size() const;

    Component& at(std::size_t index);

    const Component& at(std::size_t index) const;

    double metrics() const;

private:
    Component** data_;
    std::size_t size_;
    std::size_t capacity_;

    void swap(Collection& other) noexcept;

    void reserve(std::size_t new_capacity);
};

}
