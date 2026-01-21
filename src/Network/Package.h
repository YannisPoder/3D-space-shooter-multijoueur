#pragma once
#include "Utils.h"
#include "ByteArray.h"

namespace Network
{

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
			static inline u_int ID = 0;
		};

		Package();

		Package(const Package& package);

		void writeHeader(byte flags);

		template<typename T>
		void writeBody(T& value, u_int size = sizeof(T))
		{
			_data.writeBack(value, size);
		}

		template<typename T>
		void writeBody(T&& value, u_int size = sizeof(T)) { writeBody(value, size); }

		u_int size() const { return _data.size(); }

		char* data() { return _data.data(); }

		PackageHeader header() const { return _header; }

		void compile(u_int ID);

		static Package Parse(char* data);

	private:
		PackageHeader _header;
		ByteArray _data;
	};

}