/** \file
 * views::iota (also spelled view::iota): std::views where the standard library has ranges, else
 * a minimal stand-in.
 */
#pragma once

#if __cpp_lib_ranges >= 202106L

#include <concepts>
#include <ranges>

namespace views = std::views;
namespace view = std::views;

#else // __cpp_lib_ranges_iota

template <class T = int>
class Range
{
public:
	class Iterator
	{
		std::remove_cvref_t<T> m_value;

	public:
		constexpr Iterator(T value): m_value(value) {}

		constexpr bool operator!=(const Iterator& o) { return m_value != o.m_value; }

		constexpr Iterator& operator++()
		{
			++m_value;
			return *this;
		}

		constexpr const T& operator*() { return m_value; }
	};

private:
	std::remove_cvref_t<T> m_begin;

	std::remove_cvref_t<T> m_end;

public:
	constexpr Range(T begin, T end): m_begin(begin), m_end(end) {}

	constexpr Iterator begin() const { return m_begin; }

	constexpr Iterator end() const { return m_end; }
};

namespace views {

template <class T2, std::convertible_to<std::remove_cvref_t<T2>> T1>
inline constexpr Range<std::remove_cvref_t<T2>> iota(T1&& begin, T2&& end)
{
	return Range<std::remove_cvref_t<T2>>(begin, std::forward<T2>(end));
}

template <class T>
inline constexpr Range<std::remove_cvref_t<T>> iota(T&& begin, T&& end)
{
	return Range<std::remove_cvref_t<T>>(std::forward<T>(begin), std::forward<T>(end));
}

} // namespace views

namespace view {

using namespace ::views;

} // namespace view

#endif
