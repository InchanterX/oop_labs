#pragma once

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>

namespace lab05 {
class Complex {
public:
    Complex();
    Complex(double re, double im);
    Complex(const Complex& other);
    Complex& operator=(const Complex& other);
    Complex(Complex&& other) noexcept;
    Complex& operator=(Complex&& other) noexcept;
    ~Complex();

    bool operator<(const Complex& other) const;
    bool operator==(const Complex& other) const;
    double module() const;
    static std::uint32_t alive();
    double re() const;
    double im() const;

    friend std::ostream& operator<<(std::ostream&, const Complex&);

private:
    double re_;
    double im_;
    static std::uint32_t counter_;
    void swap(Complex& other) noexcept;
};

class Node {
public:
    std::shared_ptr<Complex> value;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
};

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Complex& value) const = 0;
};

class ModuleCriterion : public Criterion {
public:
    ModuleCriterion(double lo, double hi);
    bool matches(const Complex& value) const override;

private:
    double lo_;
    double hi_;
};

class AllCriterion : public Criterion {
public:
    bool matches(const Complex& value) const override;
};

class Selection {
public:
    Selection() = default;
    Selection(const Selection& other);
    Selection& operator=(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(Selection&& other) noexcept;
    ~Selection() = default;

    void add(const std::weak_ptr<Complex>& value);
    std::size_t size() const;
    std::size_t capacity() const;
    bool empty() const;
    const std::weak_ptr<Complex>& operator[](std::size_t index) const;

private:
    std::unique_ptr<std::weak_ptr<Complex>[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

class BinaryTree {
public:
    BinaryTree() = default;
    BinaryTree(const BinaryTree& other) = delete;
    BinaryTree& operator=(const BinaryTree& other) = delete;
    BinaryTree(BinaryTree&& other) noexcept;
    BinaryTree& operator=(BinaryTree&& other) noexcept;

    bool add(const Complex& other);
    std::weak_ptr<Complex> find(const Complex& other) const;
    bool remove(const Complex& other);
    std::int32_t size() const;
    std::int32_t Height() const;
    Selection select(const Criterion& criterion) const;
    Selection inorder() const;
    Selection reverseOrder() const;

private:
    static std::int32_t Height(const Node* node);
    static void select(const Node* node, const Criterion& criterion, Selection& result);
    static void inorder(const Node* node, Selection& result);
    static void reverseOrder(const Node* node, Selection& result);
    std::unique_ptr<Node> root;
    std::int32_t size_ = 0;
};
}  // namespace lab05
