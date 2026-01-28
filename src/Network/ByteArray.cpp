#include "ByteArray.h"

namespace Network
{

	ByteArray::ByteArray()
	{
		m_data = nullptr;
		m_capacity = 0;
		m_size = 0;
		m_overCapacity = false;
	}

	ByteArray::ByteArray(u_int _capacity, bool _overCapacity)
	{
		m_data = new char[_capacity];
		m_capacity = _capacity;
		m_overCapacity = _overCapacity;
		m_size = 0;
	}

	ByteArray::ByteArray(const ByteArray& _other)
	{
		m_size = _other.m_size;
		m_capacity = _other.m_capacity;
		m_data = new char[m_capacity];
		memcpy(m_data, _other.data(), m_size);
		m_overCapacity = _other.m_overCapacity;
	}

	ByteArray& ByteArray::operator=(const ByteArray& _other)
	{
		delete[] m_data;
		m_size = _other.m_size;
		m_capacity = _other.m_capacity;
		m_data = new char[m_capacity];
		memcpy(m_data, _other.data(), m_size);
		m_overCapacity = _other.m_overCapacity;

		return *this;
	}

	void ByteArray::shrinkToFit()
	{
		if (m_capacity == m_size)
			return;

		m_capacity = m_size;
		char* newData = new char[m_capacity];
		memmove(newData, m_data, m_size);
		delete[] m_data;
		m_data = newData;
	}

	void ByteArray::reserve(u_int _capacity)
	{
		if (_capacity <= m_capacity)
			return;

		m_capacity = _capacity;
		char* newData = new char[m_capacity];
		memmove(newData, m_data, m_size);
		delete[] m_data;
		m_data = newData;
	}

	void ByteArray::clear()
	{
		m_size = 0;
		delete[] m_data;
		m_data = new char[m_capacity];
	}

	ByteArray::~ByteArray()
	{
		delete[] m_data;
	}

}