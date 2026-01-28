#pragma once
#include "Utils.h"

namespace Network
{

	class ByteArray
	{
	public:
		ByteArray();

		ByteArray(const ByteArray& _other);

		ByteArray(u_int _capacity, bool _overCapacity = false);

		ByteArray& operator=(const ByteArray& _other);

		template<typename T>
		bool writeBack(T& _value, u_int _size = sizeof(T))
		{
			u_int newSize = m_size + _size;
			if (newSize > m_capacity)
			{
				if (m_overCapacity == false)
					return false;

				m_capacity = newSize;
				char* newData = new char[m_capacity];
				memmove(newData, m_data, m_size);
				delete[] m_data;
				m_data = newData;
			}

			memcpy(m_data + m_size, &_value, _size);

			m_size = newSize;
			return true;
		}

		template<typename T>
		bool writeBack(T&& _value, u_int _size = sizeof(T)) { return writeBack(std::forward<T&>(_value), _size); }

		template<typename T>
		bool writeFront(T& _value, u_int _size = sizeof(T))
		{
			u_int newSize = m_size + _size;
			if (newSize > m_capacity)
			{
				if (m_overCapacity == false)
					return false;

				m_capacity = newSize;
				char* newData = new char[m_capacity];
				memcpy(newData + _size, m_data, m_size);
				delete[] m_data;
				m_data = newData;
			}
			else
				memmove(m_data + _size, m_data, m_size);

			memcpy(m_data, &_value, _size);

			m_size = newSize;
			return true;
		}

		template<typename T>
		bool writeFront(T&& _value, u_int _size = sizeof(T)) { return writeFront(std::forward<T&>(_value), _size); }

		template<typename T>
		[[nodiscard]] T read(u_int _start, u_int _size = sizeof(T))
		{
			if (_start + _size > m_size)
				throw std::runtime_error("Index out of range.");

			T value;
			memcpy(&value, m_data + _start, _size);

			return value;
		}

		void shrinkToFit();

		void reserve(u_int _capacity);

		void clear();

		[[nodiscard]] u_int size() const { return m_size; }

		[[nodiscard]] u_int capacity() const { return m_capacity; }

		[[nodiscard]] char* data() const { return m_data; }

		~ByteArray();

	private:
		char* m_data;
		u_int m_size;
		u_int m_capacity;
		bool m_overCapacity;
	};

}