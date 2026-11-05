#pragma once

#include <cstddef>
#include <cstdint>
#include <iostream>

namespace lab03 {

class Complex {
public:
    Complex();
    Complex(double re, double im);

    bool operator==(const Complex& other) const;
    bool operator<(const Complex& other) const;
    bool operator>(const Complex& other) const;

    friend std::ostream& operator<<(std::ostream&, const Complex&);

private:
    double re_;
    double im_;
};

class ComplexSet {
public:
    void swap(ComplexSet& other) noexcept;

    ComplexSet();
    ComplexSet(const ComplexSet& set);
    ComplexSet& operator=(const ComplexSet& other);
    ComplexSet(ComplexSet&& other) noexcept;
    ComplexSet& operator=(ComplexSet&& other) noexcept;
    ~ComplexSet();

    bool add(const Complex&);
    bool remove(const Complex&);
    bool contains(const Complex&) const;
    bool operator()(const Complex&) const;

    std::size_t size() const;
    bool empty() const;

    ComplexSet& operator+=(const Complex&);
    ComplexSet& operator-=(const Complex&);

    ComplexSet operator|(const ComplexSet&) const;
    ComplexSet operator&(const ComplexSet&) const;
    ComplexSet operator-(const ComplexSet&) const;

    bool operator==(const ComplexSet&) const;
    bool operator!=(const ComplexSet&) const;

    friend std::ostream& operator<<(std::ostream&, const ComplexSet&);

private:
    Complex* data_;
    std::size_t size_;
    std::size_t capacity_;

    std::size_t lower_bound(const Complex&) const;
    void reserve(std::size_t);
    void print(std::ostream&) const;
};
}
