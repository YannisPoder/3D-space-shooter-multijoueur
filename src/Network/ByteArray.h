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
		bool writeBack(T& value, u_int size = sizeof(T))
		{
			u_int newSize = m_size + size;
			if (newSize > m_capacity)
			{
				if (m_overCapacity == false)
					return false;

				m_capacity = newSize;
				char* newData = new char[m_capacity];
				memcpy(newData, m_data, m_size);
				delete m_data;
				m_data = newData;
			}

			memcpy(m_data + m_size, &value, size);
			m_size = newSize;
			return true;
		}

		template<typename T>
		bool writeBack(T&& value, u_int size = sizeof(T)) { return writeBack(std::forward<T&>(value), size); }

		template<typename T>
		bool writeFront(T& value, u_int size = sizeof(T))
		{
			u_int newSize = m_size + size;
			if (newSize > m_capacity)
			{
				if (m_overCapacity == false)
					return false;

				m_capacity = newSize;
			}

			char* newData = new char[m_capacity];
			memcpy(newData, &value, size);
			memcpy(newData + size, m_data, m_size);
			delete m_data;

			m_data = newData;
			m_size = newSize;
			return true;
		}

		template<typename T>
		bool writeFront(T&& value, u_int size = sizeof(T)) { return writeFront(std::forward<T&>(value), size); }

		template<typename T>
		T read(u_int start, u_int size = sizeof(T))
		{
			if (start + size > m_size)
				throw std::runtime_error("Index out of range.");

			T value;
			memcpy(&value, m_data + start, size);

			return value;
		}

		void shrinkToFit();

		void reserve(u_int _capacity);

		void clear();

		u_int size() const { return m_size; }

		u_int capacity() const { return m_capacity; }

		char* data() const { return m_data; }

		~ByteArray();

	private:
		char* m_data;
		u_int m_size;
		u_int m_capacity;
		bool m_overCapacity;
	};

}