#pragma once
#include "Utils.h"

namespace Network
{

	class ByteArray
	{
	public:
		ByteArray();

		ByteArray(const ByteArray& _other);

		ByteArray(u_int capacity, bool overCapacity = false);

		ByteArray& operator=(const ByteArray& _other);

		template<typename T>
		bool writeBack(T& value, u_int size = sizeof(T))
		{
			int newSize = _size + size;
			if (newSize > _capacity)
			{
				if (_overCapacity == false)
					return false;

				_capacity = newSize;
				char* newData = new char[_capacity];
				memcpy(newData, _data, _size);
				if (_data != nullptr)
					delete _data;
				_data = newData;
			}

			memcpy(_data + _size, &value, size);
			_size = newSize;
			return true;
		}

		template<typename T>
		bool writeBack(T&& value, u_int size = sizeof(T)) { return writeBack(value, size); }

		template<typename T>
		bool writeFront(T& value, u_int size = sizeof(T))
		{
			int newSize = _size + size;
			if (newSize > _capacity)
			{
				if (_overCapacity == false)
					return false;

				_capacity = newSize;
			}

			char* newData = new char[_capacity];
			memcpy(newData, &value, size);
			memcpy(newData + size, _data, _size);
			if (_data != nullptr)
				delete _data;

			_data = newData;
			_size = newSize;
			return true;
		}

		template<typename T>
		bool writeFront(T&& value, u_int size = sizeof(T)) { return writeFront(value, size); }

		void shrinkToFit();

		void reserve(u_int capacity);

		u_int size() const { return _size; }

		u_int capacity() const { return _capacity; }

		char* data() const { return _data; }

		~ByteArray();

	private:
		char* _data;
		u_int _size;
		u_int _capacity;
		bool _overCapacity;
	};

}