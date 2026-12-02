#include "lab05/complex.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace lab05 {
namespace {

BinaryTree MakeTree() {
    BinaryTree tree;
    for (double key : {5.0, 3.0, 8.0, 1.0, 4.0, 6.0, 9.0, 7.0}) {
        tree.add(Complex(key, 0));
    }
    return tree;
}

void CheckOrder(const BinaryTree& tree) {
    auto values = tree.inorder();
    ASSERT_EQ(values.size(), static_cast<std::size_t>(tree.size()));
    for (std::size_t i = 1; i < values.size(); ++i) {
        ASSERT_TRUE(values[i - 1].lock());
        ASSERT_TRUE(values[i].lock());
        EXPECT_LT(values[i - 1].lock()->module(), values[i].lock()->module());
    }
}

TEST(ComplexTest, ConstructorsGettersAndModule) {
    const Complex zero;
    EXPECT_DOUBLE_EQ(zero.re(), 0);
    EXPECT_DOUBLE_EQ(zero.im(), 0);
    EXPECT_DOUBLE_EQ(zero.module(), 0);
    const Complex value(-3, 4);
    EXPECT_DOUBLE_EQ(value.re(), -3);
    EXPECT_DOUBLE_EQ(value.im(), 4);
    EXPECT_DOUBLE_EQ(value.module(), 5);
    EXPECT_DOUBLE_EQ(Complex(0.5, 0).module(), 0.5);
}

TEST(ComplexTest, RejectsNaNWithoutChangingCounter) {
    const auto before = Complex::alive();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Complex(nan, 0), std::invalid_argument);
    EXPECT_THROW(Complex(0, nan), std::invalid_argument);
    EXPECT_EQ(Complex::alive(), before);
}

TEST(ComplexTest, ComparisonsUseOnlyModule) {
    EXPECT_TRUE(Complex(3, 4) == Complex(5, 0));
    EXPECT_FALSE(Complex(3, 4) < Complex(0, -5));
    EXPECT_TRUE(Complex(1.2, 0) < Complex(1.8, 0));
    EXPECT_FALSE(Complex(2, 0) == Complex(3, 0));
}

TEST(ComplexTest, CopyMoveAndLiveCounter) {
    EXPECT_EQ(Complex::alive(), 0u);
    {
        Complex original(3, 4);
        Complex copy(original);
        Complex moved(std::move(original));
        EXPECT_EQ(Complex::alive(), 3u);
        EXPECT_DOUBLE_EQ(copy.re(), 3);
        EXPECT_DOUBLE_EQ(moved.im(), 4);
        EXPECT_DOUBLE_EQ(original.module(), 0);
        original = copy;
        EXPECT_DOUBLE_EQ(original.module(), 5);
        original = std::move(moved);
        EXPECT_DOUBLE_EQ(original.module(), 5);
        EXPECT_DOUBLE_EQ(moved.module(), 0);
        Complex& alias = original;
        original = alias;
        original = std::move(alias);
        EXPECT_DOUBLE_EQ(original.module(), 5);
        EXPECT_EQ(Complex::alive(), 3u);
    }
    EXPECT_EQ(Complex::alive(), 0u);
}

TEST(ComplexTest, Output) {
    std::ostringstream out;
    out << Complex(3, -4);
    EXPECT_EQ(out.str(), "(3, -4)");
}

TEST(TreeTest, EmptySizeHeightSearchAndRemove) {
    BinaryTree tree;
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(tree.Height(), 0);
    EXPECT_TRUE(tree.find(Complex()).expired());
    EXPECT_FALSE(tree.remove(Complex()));
    EXPECT_TRUE(tree.inorder().empty());
    EXPECT_TRUE(tree.reverseOrder().empty());
}

TEST(TreeTest, InsertAndDuplicate) {
    BinaryTree tree;
    EXPECT_TRUE(tree.add(Complex(3, 4)));
    EXPECT_EQ(tree.Height(), 1);
    EXPECT_FALSE(tree.add(Complex(0, 5)));
    EXPECT_EQ(tree.size(), 1);
    EXPECT_TRUE(tree.add(Complex(1.2, 0)));
    EXPECT_TRUE(tree.add(Complex(1.8, 0)));
    EXPECT_EQ(tree.size(), 3);
    EXPECT_EQ(tree.Height(), 3);
    CheckOrder(tree);
}

TEST(TreeTest, FindReturnsStoredRecord) {
    BinaryTree tree;
    tree.add(Complex(3, 4));
    auto found = tree.find(Complex(5, 0)).lock();
    ASSERT_TRUE(found);
    EXPECT_DOUBLE_EQ(found->re(), 3);
    EXPECT_DOUBLE_EQ(found->im(), 4);
    EXPECT_TRUE(tree.find(Complex(2, 0)).expired());
}

TEST(TreeTest, TraversalOrdersAndHeight) {
    const BinaryTree tree = MakeTree();
    auto forward = tree.inorder();
    auto reverse = tree.reverseOrder();
    EXPECT_EQ(tree.Height(), 4);
    ASSERT_EQ(forward.size(), reverse.size());
    for (std::size_t i = 0; i < forward.size(); ++i) {
        EXPECT_EQ(forward[i].lock(), reverse[reverse.size() - i - 1].lock());
    }
    CheckOrder(tree);
}

TEST(TreeTest, RemoveLeafAndMissingKey) {
    BinaryTree tree = MakeTree();
    auto found = tree.find(Complex(1, 0));
    EXPECT_TRUE(tree.remove(Complex(1, 0)));
    EXPECT_TRUE(found.expired());
    EXPECT_TRUE(tree.find(Complex(1, 0)).expired());
    EXPECT_FALSE(tree.remove(Complex(1, 0)));
    EXPECT_EQ(tree.size(), 7);
    CheckOrder(tree);
}

TEST(TreeTest, RemoveOneChildAndRoot) {
    BinaryTree tree;
    tree.add(Complex(3, 0));
    tree.add(Complex(1, 0));
    tree.add(Complex(2, 0));
    EXPECT_TRUE(tree.remove(Complex(1, 0)));
    EXPECT_FALSE(tree.find(Complex(2, 0)).expired());
    EXPECT_TRUE(tree.remove(Complex(3, 0)));
    EXPECT_EQ(tree.size(), 1);
    CheckOrder(tree);
    EXPECT_TRUE(tree.remove(Complex(2, 0)));
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(tree.Height(), 0);
}

TEST(TreeTest, RemoveTwoChildrenPreservesSuccessorRecord) {
    BinaryTree tree = MakeTree();
    auto removed = tree.find(Complex(5, 0));
    auto successor = tree.find(Complex(6, 0));
    EXPECT_TRUE(tree.remove(Complex(5, 0)));
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    EXPECT_FALSE(tree.find(Complex(7, 0)).expired());
    EXPECT_EQ(tree.find(Complex(6, 0)).lock(), successor.lock());
    CheckOrder(tree);
    EXPECT_TRUE(tree.remove(Complex(8, 0)));
    CheckOrder(tree);
}

TEST(TreeTest, RemoveRightChildAndRootWithLeftChild) {
    BinaryTree tree;
    for (double key : {5.0, 3.0, 8.0, 9.0}) {
        tree.add(Complex(key, 0));
    }
    EXPECT_TRUE(tree.remove(Complex(8, 0)));
    EXPECT_FALSE(tree.find(Complex(9, 0)).expired());
    EXPECT_TRUE(tree.remove(Complex(9, 0)));
    EXPECT_TRUE(tree.remove(Complex(5, 0)));
    EXPECT_EQ(tree.size(), 1);
    EXPECT_EQ(tree.Height(), 1);
    EXPECT_FALSE(tree.find(Complex(3, 0)).expired());
    CheckOrder(tree);
}

TEST(TreeTest, MoveConstructorAssignmentAndSelfMove) {
    EXPECT_FALSE(std::is_copy_constructible_v<BinaryTree>);
    EXPECT_FALSE(std::is_copy_assignable_v<BinaryTree>);
    BinaryTree source = MakeTree();
    auto record = source.find(Complex(5, 0));
    BinaryTree moved(std::move(source));
    EXPECT_EQ(source.size(), 0);
    EXPECT_EQ(source.Height(), 0);
    EXPECT_EQ(moved.size(), 8);
    BinaryTree target;
    target.add(Complex(20, 0));
    auto old = target.find(Complex(20, 0));
    target = std::move(moved);
    EXPECT_TRUE(old.expired());
    EXPECT_EQ(moved.size(), 0);
    EXPECT_EQ(target.find(Complex(5, 0)).lock(), record.lock());
    BinaryTree& alias = target;
    target = std::move(alias);
    EXPECT_EQ(target.size(), 8);
    EXPECT_TRUE(source.add(Complex(1, 0)));
    target = BinaryTree();
    EXPECT_TRUE(record.expired());
}

TEST(CriterionTest, IntervalBoundariesAndAll) {
    EXPECT_TRUE(std::is_abstract_v<Criterion>);
    EXPECT_TRUE(std::has_virtual_destructor_v<Criterion>);
    ModuleCriterion criterion(2, 5);
    EXPECT_FALSE(criterion.matches(Complex(1, 0)));
    EXPECT_TRUE(criterion.matches(Complex(2, 0)));
    EXPECT_TRUE(criterion.matches(Complex(4, 0)));
    EXPECT_FALSE(criterion.matches(Complex(3, 4)));
    EXPECT_FALSE(ModuleCriterion(2, 2).matches(Complex(2, 0)));
    EXPECT_TRUE(AllCriterion().matches(Complex()));
    EXPECT_THROW(ModuleCriterion(5, 2), std::invalid_argument);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(ModuleCriterion(nan, 2), std::invalid_argument);
    EXPECT_THROW(ModuleCriterion(0, nan), std::invalid_argument);
}

TEST(TreeTest, SelectUsesCriterionAndPreservesTree) {
    const BinaryTree tree = MakeTree();
    ModuleCriterion criterion(3, 7);
    auto result = tree.select(criterion);
    ASSERT_EQ(result.size(), 4u);
    for (std::size_t i = 0; i < result.size(); ++i) {
        EXPECT_DOUBLE_EQ(result[i].lock()->module(), 3 + i);
    }
    EXPECT_EQ(tree.select(AllCriterion()).size(), 8u);
    EXPECT_TRUE(tree.select(ModuleCriterion(20, 30)).empty());
    EXPECT_TRUE(BinaryTree().select(criterion).empty());
    EXPECT_EQ(tree.size(), 8);
    EXPECT_EQ(tree.Height(), 4);
    CheckOrder(tree);
}

TEST(SelectionTest, EmptyAccessAndGrowth) {
    Selection values;
    EXPECT_TRUE(values.empty());
    EXPECT_EQ(values.size(), 0u);
    EXPECT_EQ(values.capacity(), 0u);
    EXPECT_THROW(values[0], std::out_of_range);
    auto record = std::make_shared<Complex>(3, 4);
    values.add(record);
    EXPECT_EQ(values.capacity(), 1u);
    values.add(values[0]);
    EXPECT_EQ(values.capacity(), 2u);
    values.add(record);
    EXPECT_EQ(values.capacity(), 4u);
    EXPECT_EQ(values.size(), 3u);
    EXPECT_FALSE(values.empty());
    EXPECT_EQ(values[1].lock(), record);
    EXPECT_THROW(values[3], std::out_of_range);
    EXPECT_THROW(values[std::numeric_limits<std::size_t>::max()], std::out_of_range);
    record.reset();
    EXPECT_TRUE(values[0].expired());
}

TEST(SelectionTest, CopyConstructorAssignmentAndSelfAssignment) {
    BinaryTree tree = MakeTree();
    auto original = tree.inorder();
    Selection copy(original);
    ASSERT_EQ(copy.size(), original.size());
    EXPECT_NE(&copy[0], &original[0]);
    Selection assigned;
    assigned = original;
    const Selection& alias = assigned;
    assigned = alias;
    EXPECT_EQ(assigned.size(), 8u);
    copy.add(original[0]);
    EXPECT_EQ(original.size(), 8u);
    EXPECT_EQ(copy.size(), 9u);
    tree.remove(Complex(1, 0));
    EXPECT_TRUE(original[0].expired());
    EXPECT_TRUE(copy[0].expired());
    EXPECT_TRUE(assigned[0].expired());
    assigned = Selection();
    EXPECT_TRUE(assigned.empty());
    const Selection empty;
    Selection emptyCopy(empty);
    original = empty;
    EXPECT_TRUE(emptyCopy.empty());
    EXPECT_TRUE(original.empty());
}

TEST(SelectionTest, MoveConstructorAssignmentAndSelfMove) {
    BinaryTree tree = MakeTree();
    auto source = tree.inorder();
    auto record = source[0];
    Selection moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    EXPECT_THROW(source[0], std::out_of_range);
    Selection target;
    target = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_EQ(moved.capacity(), 0u);
    EXPECT_EQ(target[0].lock(), record.lock());
    Selection& alias = target;
    target = std::move(alias);
    EXPECT_EQ(target.size(), 8u);
    source.add(record);
    EXPECT_EQ(source.size(), 1u);
    target = Selection();
    EXPECT_TRUE(target.empty());
}

TEST(TreeTest, DestructionAndRemovalReleaseRecords) {
    EXPECT_EQ(Complex::alive(), 0u);
    Selection selected;
    {
        BinaryTree tree = MakeTree();
        EXPECT_EQ(Complex::alive(), 8u);
        selected = tree.inorder();
        EXPECT_TRUE(tree.remove(Complex(1, 0)));
        EXPECT_EQ(Complex::alive(), 7u);
        EXPECT_EQ(selected.size(), 8u);
        EXPECT_TRUE(selected[0].expired());
    }
    EXPECT_EQ(Complex::alive(), 0u);
    for (std::size_t i = 0; i < selected.size(); ++i) {
        EXPECT_TRUE(selected[i].expired());
    }
}

}  // namespace
}  // namespace lab05
