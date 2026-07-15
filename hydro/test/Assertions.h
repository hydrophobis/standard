#pragma once

#include <exception>
#include <iostream>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace testlib
{

namespace detail
{

struct TestEntry
{
    std::string Name;
    std::function<void()> Function;
};

inline std::vector<TestEntry>& Registry()
{
    static std::vector<TestEntry> tests;
    return tests;
}

inline void Register(std::string name, std::function<void()> function)
{
    Registry().push_back({ std::move(name), std::move(function) });
}

[[noreturn]] inline void Fail(std::string_view message, const char* file, int line)
{
    throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + std::string(message));
}

template<typename A, typename B>
std::string CompareFailure(const char* exprA, const char* exprB, const A& a, const B& b)
{
    return std::string("CHECK_EQ failed: ") + exprA + " == " + exprB;
}

} // namespace detail

struct TestResult
{
    std::size_t Passed = 0;
    std::size_t Failed = 0;
    std::vector<std::string> Failures;
};

inline TestResult RunAll()
{
    TestResult result;
    for (const auto& entry : detail::Registry())
    {
        try
        {
            entry.Function();
            ++result.Passed;
        }
        catch (const std::exception& e)
        {
            ++result.Failed;
            result.Failures.push_back(std::string("[") + entry.Name + "] " + e.what());
        }
        catch (...)
        {
            ++result.Failed;
            result.Failures.push_back(std::string("[") + entry.Name + "] unknown exception");
        }
    }
    return result;
}

inline int Report(const TestResult& result)
{
    std::cout << "Tests: " << result.Passed << " passed, " << result.Failed << " failed\n";
    for (const std::string& failure : result.Failures)
    {
        std::cout << "  " << failure << '\n';
    }
    return result.Failed == 0 ? 0 : 1;
}

} // namespace testlib

#define TEST(name) \
    static void name(); \
    namespace { struct name##_registrar { name##_registrar() { ::testlib::detail::Register(#name, name); } }; static name##_registrar name##_registrar_instance; } \
    static void name()

#define CHECK(expr) \
    do { if (!(expr)) { ::testlib::detail::Fail("CHECK failed: " #expr, __FILE__, __LINE__); } } while (false)

#define REQUIRE(expr) \
    do { if (!(expr)) { ::testlib::detail::Fail("REQUIRE failed: " #expr, __FILE__, __LINE__); } } while (false)

#define CHECK_EQ(a, b) \
    do { if (!((a) == (b))) { ::testlib::detail::Fail("CHECK_EQ failed: " #a " == " #b, __FILE__, __LINE__); } } while (false)

#define CHECK_NE(a, b) \
    do { if (!((a) != (b))) { ::testlib::detail::Fail("CHECK_NE failed: " #a " != " #b, __FILE__, __LINE__); } } while (false)

#define CHECK_NEAR(a, b, eps) \
    do { if (!(((a) >= (b) - (eps)) && ((a) <= (b) + (eps)))) { ::testlib::detail::Fail("CHECK_NEAR failed: " #a " ~ " #b, __FILE__, __LINE__); } } while (false)

#define CHECK_THROWS(expr) \
    do { bool threw = false; try { (expr); } catch (...) { threw = true; } if (!threw) { ::testlib::detail::Fail("CHECK_THROWS failed: " #expr, __FILE__, __LINE__); } } while (false)

#define REQUIRE_THROWS(expr) \
    do { bool threw = false; try { (expr); } catch (...) { threw = true; } if (!threw) { ::testlib::detail::Fail("REQUIRE_THROWS failed: " #expr, __FILE__, __LINE__); } } while (false)
