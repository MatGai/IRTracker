#ifndef IRTRACKER_HELPERS_H
#define IRTRACKER_HELPERS_H

#include <array>
#include <cstddef>
#include <utility>
#include <limits>

template<typename T, size_t C>
class CircularQueue
{
	static_assert(C > 0);
	static_assert(C <= std::numeric_limits<size_t>::max() / sizeof(T));

	std::array<T, C> buffer{};

	size_t head  = 0;
	size_t tail  = 0;
	size_t count = 0;

public: 
	[[nodiscard]]
	bool empty() const noexcept
	{
		return count == 0;
	}

	[[nodiscard]]
	bool full() const noexcept
	{
		return count == C;
	}

	[[nodiscard]]
	size_t size() const noexcept
	{
		return count;
	}

	[[nodiscard]]
	T* front() noexcept
	{
		return empty() ? nullptr : &buffer[head];
	}

	[[nodiscard]]
	bool push(T&& value) noexcept
	{
		if (full())
		{
			return false;
		}

		buffer[tail++] = std::move(value);
		if (tail >= C)
		{
			tail = 0;
		}
		++count;
		return true;
	}

	[[nodiscard]]
	bool push(const T& value) noexcept
	{
		if (full())
		{
			return false;
		}

		buffer[tail++] = value;
		if( tail >= C )
		{
			tail = 0;
		}
		++count;
		return true;
	}

	[[nodiscard]]
	bool pop(T& value) noexcept
	{
		if( empty() )
		{
			return false;
		}

		value = std::move(buffer[head++]);
		if( head >= C )
		{
			head = 0;
		}
		--count;
		return true;
	}	
};

#endif // !IRTRACKER_HELPERS_H