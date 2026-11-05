#include "lab03/complex.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace lab03 {

Complex::Complex() : re_(0), im_(0) {}
Complex::Complex(double re, double im) : re_(re), im_(im) {}

bool Complex::operator==(const Complex& other) const {
    return (re_ == other.re_ && im_ == other.im_);
};

bool Complex::operator<(const Complex& other) const {
    return (re_ < other.re_ || (re_ == other.re_ && im_ < other.im_));
}

bool Complex::operator>(const Complex& other) const {
    return (re_ > other.re_ || (re_ == other.re_ && im_ > other.im_));
}

std::ostream& operator<<(std::ostream& out, const Complex& value) {
    return out << '(' << value.re_ << ", " << value.im_ << ')';
}

void ComplexSet::swap(ComplexSet& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

ComplexSet::ComplexSet() : data_(nullptr), size_(0), capacity_(0) {}

ComplexSet::ComplexSet(const ComplexSet& other)
    : data_(new Complex[other.capacity_]), size_(other.size_), capacity_(other.capacity_) {
    for (std::size_t i = 0; i < size_; ++i) {
        data_[i] = other.data_[i];
    }
}

ComplexSet& ComplexSet::operator=(const ComplexSet& other) {
    if (this != &other) {
        ComplexSet tmp(other);
        swap(tmp);
    }
    return *this;
}

ComplexSet::ComplexSet(ComplexSet&& other) noexcept
    : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
}

ComplexSet& ComplexSet::operator=(ComplexSet&& other) noexcept {
    if (this != &other) {
        ComplexSet tmp(std::move(other));
        swap(tmp);
    }
    return *this;
}

ComplexSet::~ComplexSet() {
    delete[] data_;
}

std::size_t ComplexSet::lower_bound(const Complex& element) const {
    std::size_t left = 0;
    std::size_t right = size_;

    while (left < right) {
        const std::size_t middle = left + (right - left) / 2;

        if (data_[middle] < element) {
            left = middle + 1;
        } else {
            right = middle;
        }
    }

    return left;
}

void ComplexSet::reserve(std::size_t new_capacity) {
    if (new_capacity <= capacity_) {
        return;
    }

    Complex* new_data = new Complex[new_capacity];

    for (std::size_t i = 0; i < size_; ++i) {
        new_data[i] = data_[i];
    }

    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
}

bool ComplexSet::add(const Complex& element) {
    const std::size_t position = lower_bound(element);

    if (position < size_ && data_[position] == element) {
        return false;
    }

    if (size_ == capacity_) {
        reserve(capacity_ == 0 ? 1 : capacity_ * 2);
    }

    for (std::size_t i = size_; i > position; --i) {
        data_[i] = data_[i - 1];
    }

    data_[position] = element;
    ++size_;
    return true;
}

bool ComplexSet::remove(const Complex& element) {
    const std::size_t position = lower_bound(element);
    if (position == size_ || !(data_[position] == element)) {
        return false;
    }

    for (std::size_t i = position; i + 1 < size_; ++i) {
        data_[i] = data_[i + 1];
    }

    --size_;
    return true;
}

bool ComplexSet::contains(const Complex& element) const {
    const std::size_t position = lower_bound(element);
    return position < size_ && data_[position] == element;
}

std::size_t ComplexSet::size() const {
    return size_;
};
bool ComplexSet::empty() const {
    return (size_ == 0);
};

ComplexSet& ComplexSet::operator+=(const Complex& other) {
    add(other);
    return *this;
}
ComplexSet& ComplexSet::operator-=(const Complex& other) {
    remove(other);
    return *this;
}

bool ComplexSet::operator()(const Complex& element) const {
    return contains(element);
}

ComplexSet ComplexSet::operator|(const ComplexSet& other) const {
    ComplexSet set;
    set.reserve(size_ + other.size_);
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < size_ && j < other.size_) {
        if (data_[i] < other.data_[j]) {
            set.data_[set.size_++] = data_[i++];
        } else if (other.data_[j] < data_[i]) {
            set.data_[set.size_++] = other.data_[j++];
        } else {
            set.data_[set.size_++] = data_[i++];
            ++j;
        }
    }
    while (i < size_) {
        set.data_[set.size_++] = data_[i++];
    }
    while (j < other.size_) {
        set.data_[set.size_++] = other.data_[j++];
    }
    return set;
}

ComplexSet ComplexSet::operator&(const ComplexSet& other) const {
    ComplexSet set;
    set.reserve(size_ < other.size_ ? size_ : other.size_);
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < size_ && j < other.size_) {
        if (data_[i] < other.data_[j]) {
            ++i;
        } else if (other.data_[j] < data_[i]) {
            ++j;
        } else {
            set.data_[set.size_++] = data_[i++];
            ++j;
        }
    }
    return set;
}

ComplexSet ComplexSet::operator-(const ComplexSet& other) const {
    ComplexSet set;
    set.reserve(size_);
    std::size_t i = 0;
    std::size_t j = 0;
    while (i < size_ && j < other.size_) {
        if (data_[i] < other.data_[j]) {
            set.data_[set.size_++] = data_[i++];
        } else if (other.data_[j] < data_[i]) {
            ++j;
        } else {
            ++i;
            ++j;
        }
    }
    while (i < size_) {
        set.data_[set.size_++] = data_[i++];
    }
    return set;
}

bool ComplexSet::operator==(const ComplexSet& other) const {
    if (size_ != other.size_) {
        return false;
    }
    for (std::size_t i = 0; i < size_; ++i) {
        if (!(data_[i] == other.data_[i])) {
            return false;
        }
    }
    return true;
}

bool ComplexSet::operator!=(const ComplexSet& other) const {
    return !(*this == other);
}

void ComplexSet::print(std::ostream& os) const {
    os << "{ ";
    for (std::size_t i = 0; i < size_; ++i) {
        if (i != 0) {
            os << ", ";
        }
        os << data_[i];
    }
    os << (size_ == 0 ? "}" : " }");
}

std::ostream& operator<<(std::ostream& os, const ComplexSet& set) {
    set.print(os);
    return os;
}

}  // namespace lab03
