#include "ByteArray.h"

namespace Network
{

	ByteArray::ByteArray()
	{
		_data = nullptr;
		_capacity = 0;
		_size = 0;
		_overCapacity = false;
	}

	ByteArray::ByteArray(u_int capacity, bool overCapacity)
	{
		_data = new char[capacity];
		_capacity = capacity;
		_overCapacity = overCapacity;
		_size = 0;
	}

	ByteArray::ByteArray(const ByteArray& _other)
	{
		_size = _other._size;
		_capacity = _other._capacity;
		_data = new char[_capacity];
		memcpy(_data, _other.data(), _size);
		_overCapacity = _other._overCapacity;
	}

	ByteArray& ByteArray::operator=(const ByteArray& _other)
	{
		_size = _other._size;
		_capacity = _other._capacity;
		_data = new char[_capacity];
		memcpy(_data, _other.data(), _size);
		_overCapacity = _other._overCapacity;

		return *this;
	}

	void ByteArray::shrinkToFit()
	{
		if (_capacity == _size)
			return;

		_capacity = _size;
		char* newData = new char[_size];
		memcpy(newData, _data, _size);
		if (_data != nullptr)
			delete _data;
		_data = newData;
	}

	void ByteArray::reserve(u_int capacity)
	{
		_capacity = capacity;
		char* newData = new char[_capacity];

		memcpy(newData, _data, _size);
		if (_data != nullptr)
			delete _data;
		_data = newData;
	}

	ByteArray::~ByteArray()
	{
		if (_data != nullptr)
			delete _data;
	}

}