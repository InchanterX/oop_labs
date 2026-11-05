#include "lab03/complex.hpp"

#include <sstream>
#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace lab03 {
namespace {

std::string ToStr(const Complex& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

std::string ToStr(const ComplexSet& set) {
    std::ostringstream out;
    out << set;
    return out.str();
}

ComplexSet MakeSet() {
    ComplexSet set;
    set.add(Complex(2, 3));
    set.add(Complex(0, 0));
    set.add(Complex(2, -1));
    return set;
}

TEST(ComplexTest, DefaultAndOutput) {
    EXPECT_TRUE(Complex() == Complex(0, 0));
    EXPECT_EQ(ToStr(Complex()), "(0, 0)");
    EXPECT_EQ(ToStr(Complex(-2, 1.5)), "(-2, 1.5)");
}

TEST(ComplexTest, Equality) {
    EXPECT_TRUE(Complex(1, 2) == Complex(1, 2));
    EXPECT_FALSE(Complex(1, 2) == Complex(1, 3));
    EXPECT_FALSE(Complex(1, 2) == Complex(0, 2));
}

TEST(ComplexTest, LexicographicOrder) {
    EXPECT_TRUE(Complex(1, 100) < Complex(2, -100));
    EXPECT_TRUE(Complex(2, -1) < Complex(2, 3));
    EXPECT_TRUE(Complex(2, -100) > Complex(1, 100));
    EXPECT_TRUE(Complex(2, 3) > Complex(2, -1));
    EXPECT_FALSE(Complex(2, 3) < Complex(2, 3));
    EXPECT_FALSE(Complex(2, 3) > Complex(2, 3));
}

TEST(ComplexSetTest, DefaultIsEmpty) {
    const ComplexSet set;
    EXPECT_EQ(set.size(), 0u);
    EXPECT_TRUE(set.empty());
    EXPECT_FALSE(set.contains(Complex()));
    EXPECT_FALSE(set(Complex()));
    EXPECT_EQ(ToStr(set), "{ }");
}

TEST(ComplexSetTest, AddSortedAndRejectDuplicate) {
    ComplexSet set;
    EXPECT_TRUE(set.add(Complex(2, 3)));
    EXPECT_TRUE(set.add(Complex(0, 0)));
    EXPECT_TRUE(set.add(Complex(2, -1)));
    EXPECT_FALSE(set.add(Complex(2, 3)));
    EXPECT_EQ(set.size(), 3u);
    EXPECT_FALSE(set.empty());
    EXPECT_EQ(ToStr(set), "{ (0, 0), (2, -1), (2, 3) }");
}

TEST(ComplexSetTest, ContainsAndCallAgree) {
    const ComplexSet set = MakeSet();
    const Complex values[]{Complex(-1, 0), Complex(0, 0), Complex(1, 0),
                           Complex(2, -1), Complex(2, 3), Complex(3, 0)};
    const bool expected[]{false, true, false, true, true, false};
    for (std::size_t i = 0; i < 6; ++i) {
        EXPECT_EQ(set.contains(values[i]), expected[i]);
        EXPECT_EQ(set(values[i]), expected[i]);
    }
}

TEST(ComplexSetTest, RemoveMiddleAndMissing) {
    ComplexSet set = MakeSet();
    EXPECT_FALSE(set.remove(Complex(1, 0)));
    EXPECT_FALSE(set.remove(Complex(9, 0)));
    EXPECT_TRUE(set.remove(Complex(2, -1)));
    EXPECT_EQ(set.size(), 2u);
    EXPECT_EQ(ToStr(set), "{ (0, 0), (2, 3) }");
}

TEST(ComplexSetTest, RemoveFirstLastAndEmpty) {
    ComplexSet set = MakeSet();
    EXPECT_TRUE(set.remove(Complex(0, 0)));
    EXPECT_TRUE(set.remove(Complex(2, 3)));
    EXPECT_TRUE(set.remove(Complex(2, -1)));
    EXPECT_TRUE(set.empty());
    EXPECT_FALSE(set.remove(Complex()));
    EXPECT_TRUE(set.add(Complex(4, 5)));
    EXPECT_EQ(ToStr(set), "{ (4, 5) }");
}

TEST(ComplexSetTest, CopyConstructorIsIndependent) {
    const ComplexSet original = MakeSet();
    ComplexSet copy(original);
    EXPECT_EQ(copy, original);
    copy.remove(Complex(0, 0));
    copy.add(Complex(8, 9));
    EXPECT_TRUE(original.contains(Complex(0, 0)));
    EXPECT_FALSE(original.contains(Complex(8, 9)));
    EXPECT_NE(copy, original);
}

TEST(ComplexSetTest, CopyEmpty) {
    const ComplexSet empty;
    ComplexSet copy(empty);
    EXPECT_TRUE(copy.empty());
    EXPECT_TRUE(copy.add(Complex(1, 2)));
    EXPECT_TRUE(empty.empty());
}

TEST(ComplexSetTest, CopyAssignmentAndSelfAssignment) {
    const ComplexSet original = MakeSet();
    ComplexSet copy;
    copy.add(Complex(9, 9));
    EXPECT_EQ(&(copy = original), &copy);
    EXPECT_EQ(copy, original);
    copy.remove(Complex(0, 0));
    EXPECT_TRUE(original.contains(Complex(0, 0)));
    const ComplexSet& alias = copy;
    copy = alias;
    EXPECT_EQ(copy.size(), 2u);
    copy = ComplexSet();
    EXPECT_TRUE(copy.empty());
}

TEST(ComplexSetTest, MoveConstructorAndSourceReuse) {
    ComplexSet source = MakeSet();
    const ComplexSet expected(source);
    const ComplexSet moved(std::move(source));
    EXPECT_EQ(moved, expected);
    EXPECT_TRUE(source.empty());
    EXPECT_FALSE(source.contains(Complex()));
    EXPECT_TRUE(source.add(Complex(7, 8)));
    EXPECT_EQ(moved, expected);
}

TEST(ComplexSetTest, MoveEmpty) {
    ComplexSet source;
    ComplexSet moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(moved.empty());
    EXPECT_TRUE(moved.add(Complex(1, 2)));
}

TEST(ComplexSetTest, MoveAssignmentAndSelfMove) {
    ComplexSet source = MakeSet();
    const ComplexSet expected(source);
    ComplexSet target;
    target.add(Complex(9, 9));
    EXPECT_EQ(&(target = std::move(source)), &target);
    EXPECT_EQ(target, expected);
    EXPECT_TRUE(source.empty());
    EXPECT_TRUE(source.add(Complex(8, 8)));
    ComplexSet& alias = target;
    target = std::move(alias);
    EXPECT_EQ(target, expected);
    ComplexSet empty;
    target = std::move(empty);
    EXPECT_TRUE(target.empty());
    EXPECT_TRUE(empty.empty());
}

TEST(ComplexSetTest, SwapAndSelfSwap) {
    ComplexSet a = MakeSet();
    const ComplexSet expected(a);
    ComplexSet b;
    a.swap(b);
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(b, expected);
    b.swap(b);
    EXPECT_EQ(b, expected);
}

TEST(ComplexSetTest, CompoundOperatorsReturnSelf) {
    ComplexSet set;
    EXPECT_EQ(&(set += Complex(1, 2)), &set);
    (set += Complex(1, 2)) += Complex(3, 4);
    EXPECT_EQ(set.size(), 2u);
    EXPECT_EQ(&(set -= Complex(1, 2)), &set);
    (set -= Complex(1, 2)) -= Complex(3, 4);
    EXPECT_TRUE(set.empty());
}

TEST(ComplexSetTest, SetOperationsAndUnchangedOperands) {
    const ComplexSet a = MakeSet();
    ComplexSet b;
    b += Complex(-1, 0);
    b += Complex(2, -1);
    b += Complex(4, 5);
    const ComplexSet original_b(b);
    EXPECT_EQ(ToStr(a | b), "{ (-1, 0), (0, 0), (2, -1), (2, 3), (4, 5) }");
    EXPECT_EQ(ToStr(a & b), "{ (2, -1) }");
    EXPECT_EQ(ToStr(a - b), "{ (0, 0), (2, 3) }");
    EXPECT_EQ(ToStr(b - a), "{ (-1, 0), (4, 5) }");
    EXPECT_EQ(a, MakeSet());
    EXPECT_EQ(b, original_b);
}

TEST(ComplexSetTest, SetOperationsWithEmptyAndSelf) {
    const ComplexSet a = MakeSet();
    const ComplexSet empty;
    EXPECT_EQ(a | empty, a);
    EXPECT_EQ(empty | a, a);
    EXPECT_EQ(a | a, a);
    EXPECT_EQ(a & a, a);
    EXPECT_TRUE((a & empty).empty());
    EXPECT_TRUE((empty & a).empty());
    EXPECT_EQ(a - empty, a);
    EXPECT_TRUE((empty - a).empty());
    EXPECT_TRUE((a - a).empty());
    EXPECT_TRUE((empty | empty).empty());
}

TEST(ComplexSetTest, DisjointSetOperations) {
    ComplexSet a;
    ComplexSet b;
    a += Complex(0, 0);
    b += Complex(1, 0);
    EXPECT_EQ(ToStr(a | b), "{ (0, 0), (1, 0) }");
    EXPECT_TRUE((a & b).empty());
    EXPECT_EQ(a - b, a);
}

TEST(ComplexSetTest, EqualityChecksSizeAndElements) {
    ComplexSet a = MakeSet();
    ComplexSet b;
    b += Complex(2, -1);
    b += Complex(2, 3);
    b += Complex(0, 0);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_FALSE(a == ComplexSet());
    EXPECT_FALSE(ComplexSet() == a);
    EXPECT_TRUE(ComplexSet() == ComplexSet());
    b.remove(Complex(2, 3));
    EXPECT_NE(a, b);
    b.add(Complex(9, 9));
    EXPECT_NE(a, b);
}

TEST(ComplexSetTest, StressAddAndRejectDuplicates) {
    ComplexSet set;
    for (int i = 999; i >= 0; --i) {
        ASSERT_TRUE(set.add(Complex(i, -i)));
    }
    EXPECT_EQ(set.size(), 1000u);
    for (int i = 0; i < 1000; ++i) {
        EXPECT_TRUE(set.contains(Complex(i, -i)));
        EXPECT_FALSE(set.add(Complex(i, -i)));
    }
    EXPECT_EQ(set.size(), 1000u);
}

}
}
