#include <iomanip>
#include <iostream>

#include "lab05/complex.hpp"

void Print(const lab05::Selection& values) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (auto value = values[i].lock()) {
            std::cout << *value << " module=" << value->module() << '\n';
        } else {
            std::cout << "expired\n";
        }
    }
}

int main() {
    std::cout << std::setprecision(6);
    lab05::BinaryTree tree;
    tree.add(lab05::Complex(3, 4));
    tree.add(lab05::Complex(1, 0));
    tree.add(lab05::Complex(0, 3));
    tree.add(lab05::Complex(6, 8));
    std::cout << "Tree: size=" << tree.size() << " height=" << tree.Height() << '\n';
    Print(tree.inorder());
    lab05::ModuleCriterion criterion(2, 6);
    auto selected = tree.select(criterion);
    std::cout << "Module in [2, 6):\n";
    Print(selected);
    tree.remove(lab05::Complex(5, 0));
    std::cout << "After removing module 5: " << selected.size() << " references\n";
    Print(selected);
}
