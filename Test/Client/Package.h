#pragma once
#include "Utils.h"
#include "ByteArray.h"

namespace Network
{
	class Manager;
	
	class Package
	{
	public:
		enum FLAGS : byte
		{
			UNSAFE = 0b00000001,
			QUESTION = 0b00000010,
			RESPONSE = 0b00000100
		};

		struct PackageHeader
		{
			u_int magicNumber = MAGIC_NUMBER;
			u_int checksum = 0;
			u_int clientID = 0;
			u_int packageID = ++ID;
			byte flags = 0;
			u_int bodySize = 0;

		private:
			static PackageHeader parse(char* _data);

			static inline u_int ID = 0;
			friend class Network::Package;
		};

		Package();

		Package(const Package& _package);

		void writeHeader(byte _flags);

		template<typename T>
		void writeBackBody(T& _value, u_int _size = sizeof(T)) { m_data.writeBack(_value, _size); }

		template<typename T>
		void writeBackBody(T&& _value, u_int _size = sizeof(T)) { writeBackBody(std::forward<T&>(_value), _size); }

		template<typename T>
		void writeFrontBody(T& _value, u_int _size = sizeof(T)) { m_data.writeFront(_value, _size); }

		template<typename T>
		void writeFrontBody(T&& _value, u_int _size = sizeof(T)) { writeFrontBody(std::forward<T&>(_value), _size); }

		u_int size() const { return m_data.size(); }

		char* data() const { return m_data.data(); }

		PackageHeader header() const { return m_header; }

		static Package Parse(char* _data);

	private:
		void compile(u_int _id);
		
		PackageHeader m_header;
		ByteArray m_data;

		friend class Network::Manager;
	};

}