
#define BOOST_TEST_MODULE PUBLIC
#include <boost/test/included/unit_test.hpp>


#include <customObj/files/ObjectPool.h>
#include <string>
#include <utility>

namespace customObj::files::Test {

BOOST_AUTO_TEST_SUITE(PublicTests)

BOOST_AUTO_TEST_CASE(Test1) {
    ObjectPool<std::pair<int, int>> pool{};

    BOOST_CHECK_EQUAL(pool.capacity(), 1);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 0);

    int first = 1027;
    int second = -59;
    std::pair<int, int>& pair = pool.alloc(std::pair<int, int>{first, second});
    BOOST_CHECK_EQUAL(pool.capacity(), 1);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 1);
    BOOST_CHECK_EQUAL(pair.first, first);
    BOOST_CHECK_EQUAL(pair.second, second);

    pool.free(pair);
    BOOST_CHECK_EQUAL(pool.capacity(), 1);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 0);
}

BOOST_AUTO_TEST_CASE(Test2) {
    ObjectPool<char> pool{5};

    BOOST_CHECK_EQUAL(pool.capacity(), 5);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 0);

    char &c0 = pool.alloc('X');
    BOOST_CHECK_EQUAL(pool.capacity(), 5);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 1);
    BOOST_CHECK_EQUAL(c0, 'X');

    char &c1 = pool.alloc('Y');
    BOOST_CHECK_EQUAL(pool.capacity(), 5);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 2);
    BOOST_CHECK_EQUAL(c1, 'Y');

    char &c2 = pool.alloc('Z');
    BOOST_CHECK_EQUAL(pool.capacity(), 5);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 3);
    BOOST_CHECK_EQUAL(c2, 'Z');

    pool.free(c0);
    pool.free(c1);
    pool.free(c2);

    BOOST_CHECK_EQUAL(pool.capacity(), 5);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 0);
}

BOOST_AUTO_TEST_CASE(Test3) {
    ObjectPool<std::string> pool{10};

    std::string &option     = pool.alloc("OPTION");
    std::string &future     = pool.alloc("FUTURE");
    std::string &stock      = pool.alloc("STOCK");
    std::string &expiration = pool.alloc("EXPIRATION");
    std::string &underlying = pool.alloc("UNDERLYING");
    std::string &volatility = pool.alloc("VOLATILITY");

    BOOST_CHECK_EQUAL(option, "OPTION");
    BOOST_CHECK_EQUAL(future, "FUTURE");
    BOOST_CHECK_EQUAL(stock, "STOCK");
    BOOST_CHECK_EQUAL(expiration, "EXPIRATION");
    BOOST_CHECK_EQUAL(underlying, "UNDERLYING");
    BOOST_CHECK_EQUAL(volatility, "VOLATILITY");

    BOOST_CHECK_EQUAL(pool.capacity(), 10);
    BOOST_CHECK_EQUAL(pool.numAllocated(), 6);
}

BOOST_AUTO_TEST_CASE(Test4) {
    struct Element {
        int value;
        explicit Element(int v) noexcept : value(v) {}
    };

    ObjectPool<Element> pool{};

    int value = 10000;
    Element &element = pool.alloc(value);
    BOOST_CHECK_EQUAL(element.value, value);

    pool.free(element);
}

BOOST_AUTO_TEST_SUITE_END()

} // namespace customObj::files::Test
