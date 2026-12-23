#pragma once

#include <cassert>
#include <cstdlib>
#include <cstring>

#include "Core/Allocators/Memory.h"

class BlockAllocator
{
	size_t m_size = 0;
	uint8_t* base = nullptr;

public:
	size_t size() const { return m_size; }

	BlockAllocator()
		: m_size(0), base(nullptr)
	{}

	~BlockAllocator()
	{
		if (base != nullptr)
		{
			free(base);
		}
	}

	BlockAllocator(const BlockAllocator& inOther)
	{
		reserve(inOther.m_size);
		memcpy(base, inOther.base, inOther.m_size);
	}

	BlockAllocator& operator=(const BlockAllocator& inOther)
	{
		if (this != &inOther)
		{
			reserve(inOther.m_size);
			memcpy(base, inOther.base, inOther.m_size);
		}
		return *this;
	}

	BlockAllocator(BlockAllocator&& inOther) noexcept
		: m_size(inOther.m_size), base(inOther.base)
	{
		inOther.m_size = 0;
		inOther.base = 0;
	}

	BlockAllocator& operator=(BlockAllocator&& inOther) noexcept
	{
		if (this != &inOther)
		{
			m_size = inOther.m_size;
			base = inOther.base;

			inOther.m_size = 0;
			inOther.base = nullptr;
		}
		return *this;
	}

	void reserve(size_t inSize)
	{
		uint8_t* newBase = (uint8_t*)std::malloc(inSize);

		if (base != nullptr)
		{
			memcpy(newBase, base, std::min(m_size, inSize));
			free(base);
		}

		base = newBase;
		m_size = inSize;
		
		reset();
	}

	void reset()
	{
		for (size_t i = 0; i < m_size; ++i)
		{
			uint8_t* mem = base + i;
			*mem = 0;
		}
	}

	void place(size_t inOffset, const void* inData, size_t inSize)
	{
		assert(inOffset + inSize <= m_size);
		memcpy(get(inOffset), inData, inSize);
	}

	uint8_t* get(size_t inOffset)
	{
		return base + inOffset;
	}

	const uint8_t* get(size_t inOffset) const
	{
		return base + inOffset;
	}
};