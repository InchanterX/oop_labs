#include <iostream>

#include "lab03/complex.hpp"

int main() {
    lab03::ComplexSet a;
    a += lab03::Complex(2, 1);
    a += lab03::Complex(0, 0);
    a += lab03::Complex(1, -2);

    lab03::ComplexSet b;
    b += lab03::Complex(1, -2);
    b += lab03::Complex(3, 4);

    std::cout << a << '\n';
    std::cout << b << '\n';
    std::cout << (a | b) << '\n';
    std::cout << (a & b) << '\n';
    std::cout << (a - b) << '\n';

    a -= lab03::Complex(0, 0);
    std::cout << a << '\n';
    std::cout << std::boolalpha << a(lab03::Complex(2, 1)) << '\n';
    return 0;
}
