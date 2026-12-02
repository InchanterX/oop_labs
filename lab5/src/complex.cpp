#include "lab05/complex.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

namespace lab05 {

std::uint32_t Complex::counter_ = 0;

Complex::Complex() : re_(0), im_(0) {
    ++counter_;
}

Complex::Complex(double re, double im) : re_(re), im_(im) {
    if (std::isnan(re) || std::isnan(im)) {
        throw std::invalid_argument("Complex components must not be NaN");
    }
    ++counter_;
}

Complex::Complex(const Complex& other) : re_(other.re_), im_(other.im_) {
    ++counter_;
}

Complex::~Complex() {
    --counter_;
}

std::uint32_t Complex::alive() {
    return counter_;
}

Complex& Complex::operator=(const Complex& other) {
    if (this != &other) {
        Complex tmp(other);
        swap(tmp);
    }
    return *this;
}

Complex::Complex(Complex&& other) noexcept : re_(other.re_), im_(other.im_) {
    ++counter_;
    other.re_ = 0;
    other.im_ = 0;
}

Complex& Complex::operator=(Complex&& other) noexcept {
    if (this != &other) {
        Complex tmp(std::move(other));
        swap(tmp);
    }
    return *this;
}

void Complex::swap(Complex& other) noexcept {
    std::swap(re_, other.re_);
    std::swap(im_, other.im_);
}

double Complex::module() const {
    return std::hypot(re_, im_);
}

double Complex::re() const {
    return re_;
}

double Complex::im() const {
    return im_;
}

bool Complex::operator<(const Complex& other) const {
    return module() < other.module();
}

bool Complex::operator==(const Complex& other) const {
    return module() == other.module();
};

std::ostream& operator<<(std::ostream& out, const Complex& value) {
    return out << '(' << value.re_ << ", " << value.im_ << ')';
}

ModuleCriterion::ModuleCriterion(double lo, double hi) : lo_(lo), hi_(hi) {
    if (std::isnan(lo) || std::isnan(hi) || lo > hi) {
        throw std::invalid_argument("Invalid module interval");
    }
}

bool ModuleCriterion::matches(const Complex& value) const {
    return lo_ <= value.module() && value.module() < hi_;
}

bool AllCriterion::matches(const Complex&) const {
    return true;
}

Selection::Selection(const Selection& other) : size_(other.size_), capacity_(other.capacity_) {
    if (capacity_ != 0) {
        data_ = std::make_unique<std::weak_ptr<Complex>[]>(capacity_);
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }
}

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        Selection tmp(other);
        std::swap(data_, tmp.data_);
        std::swap(size_, tmp.size_);
        std::swap(capacity_, tmp.capacity_);
    }
    return *this;
}

Selection::Selection(Selection&& other) noexcept
    : data_(std::move(other.data_)), size_(other.size_), capacity_(other.capacity_) {
    other.size_ = 0;
    other.capacity_ = 0;
}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        data_ = std::move(other.data_);
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.size_ = 0;
        other.capacity_ = 0;
    }
    return *this;
}

void Selection::add(const std::weak_ptr<Complex>& value) {
    std::weak_ptr<Complex> saved = value;
    if (size_ == capacity_) {
        std::size_t new_capacity = 1;
        if (capacity_ != 0) {
            new_capacity = capacity_ * 2;
        }
        auto new_data = std::make_unique<std::weak_ptr<Complex>[]>(new_capacity);
        for (std::size_t i = 0; i < size_; ++i) {
            new_data[i] = std::move(data_[i]);
        }
        data_ = std::move(new_data);
        capacity_ = new_capacity;
    }
    data_[size_] = saved;
    ++size_;
}

std::size_t Selection::size() const {
    return size_;
}

std::size_t Selection::capacity() const {
    return capacity_;
}

bool Selection::empty() const {
    return size_ == 0;
}

const std::weak_ptr<Complex>& Selection::operator[](std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Selection index out of range");
    }
    return data_[index];
}

Selection BinaryTree::select(const Criterion& criterion) const {
    Selection result;
    select(root.get(), criterion, result);
    return result;
}

void BinaryTree::select(const Node* node, const Criterion& criterion, Selection& result) {
    if (node == nullptr) {
        return;
    }
    select(node->left.get(), criterion, result);
    if (criterion.matches(*node->value)) {
        result.add(node->value);
    }
    select(node->right.get(), criterion, result);
}

Selection BinaryTree::inorder() const {
    Selection result;
    inorder(root.get(), result);
    return result;
}

void BinaryTree::inorder(const Node* node, Selection& result) {
    if (node == nullptr) {
        return;
    }
    inorder(node->left.get(), result);
    result.add(node->value);
    inorder(node->right.get(), result);
}

Selection BinaryTree::reverseOrder() const {
    Selection result;
    reverseOrder(root.get(), result);
    return result;
}

void BinaryTree::reverseOrder(const Node* node, Selection& result) {
    if (node == nullptr) {
        return;
    }
    reverseOrder(node->right.get(), result);
    result.add(node->value);
    reverseOrder(node->left.get(), result);
}

BinaryTree::BinaryTree(BinaryTree&& other) noexcept : root(std::move(other.root)), size_(other.size_) {
    other.size_ = 0;
}

BinaryTree& BinaryTree::operator=(BinaryTree&& other) noexcept {
    if (this != &other) {
        root = std::move(other.root);
        size_ = other.size_;
        other.size_ = 0;
    }
    return *this;
}

std::int32_t BinaryTree::size() const {
    return size_;
}

std::int32_t BinaryTree::Height() const {
    return Height(root.get());
}

std::int32_t BinaryTree::Height(const Node* node) {
    if (node == nullptr) {
        return 0;
    }
    std::int32_t left_height = Height(node->left.get());
    std::int32_t right_height = Height(node->right.get());
    if (left_height > right_height) {
        return left_height + 1;
    }
    return right_height + 1;
}

bool BinaryTree::add(const Complex& other) {
    double number = other.module();
    Node* last_node = root.get();
    Node* current_node = root.get();
    bool direction = 0;
    while (current_node != nullptr) {
        if (current_node->value->module() == number) {
            return false;
        }
        if (current_node->value->module() < number) {
            last_node = current_node;
            current_node = current_node->right.get();
            direction = 1;
        } else {
            last_node = current_node;
            current_node = current_node->left.get();
            direction = 0;
        }
    }

    auto new_node = std::make_unique<Node>();
    new_node->value = std::make_shared<Complex>(other);
    if (!root) {
        root = std::move(new_node);
    } else if (direction) {
        last_node->right = std::move(new_node);
    } else {
        last_node->left = std::move(new_node);
    }
    ++size_;
    return true;
}

std::weak_ptr<Complex> BinaryTree::find(const Complex& other) const {
    double number = other.module();
    Node* current_node = root.get();
    while (current_node != nullptr) {
        if (current_node->value->module() == number) {
            return current_node->value;
        } else if (current_node->value->module() < number) {
            current_node = current_node->right.get();
        } else {
            current_node = current_node->left.get();
        }
    }
    return {};
}

bool BinaryTree::remove(const Complex& other) {
    double number = other.module();
    Node* last_node = root.get();
    Node* current_node = root.get();
    bool direction = 0;
    while (current_node != nullptr) {
        if (current_node->value->module() == number) {
            if (current_node->left && current_node->right) {
                Node* successor_parent = current_node;
                Node* successor = current_node->right.get();
                while (successor->left) {
                    successor_parent = successor;
                    successor = successor->left.get();
                }
                current_node->value = std::move(successor->value);
                std::unique_ptr<Node> removed;
                if (successor_parent == current_node) {
                    removed = std::move(successor_parent->right);
                } else {
                    removed = std::move(successor_parent->left);
                }
                if (successor_parent == current_node) {
                    successor_parent->right = std::move(removed->right);
                } else {
                    successor_parent->left = std::move(removed->right);
                }
            } else {
                std::unique_ptr<Node> removed;
                if (current_node == root.get()) {
                    removed = std::move(root);
                } else if (direction) {
                    removed = std::move(last_node->right);
                } else {
                    removed = std::move(last_node->left);
                }
                std::unique_ptr<Node> child;
                if (removed->left) {
                    child = std::move(removed->left);
                } else {
                    child = std::move(removed->right);
                }
                if (last_node == current_node) {
                    root = std::move(child);
                } else if (direction) {
                    last_node->right = std::move(child);
                } else {
                    last_node->left = std::move(child);
                }
            }
            --size_;
            return true;
        }
        if (current_node->value->module() < number) {
            last_node = current_node;
            current_node = current_node->right.get();
            direction = 1;
        } else {
            last_node = current_node;
            current_node = current_node->left.get();
            direction = 0;
        }
    }
    return false;
}

}  // namespace lab05
