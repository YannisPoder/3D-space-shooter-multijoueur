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
			u_int packageID = 0;
			byte flags = 0;
			u_int bodySize = 0;

		private:
			[[nodiscard]] static PackageHeader Parse(char* _data);

			static inline u_int ID = 0;
			friend class Network::Package;
		};

		Package();

		Package(const Package& _package);

		void WriteHeader(byte _flags);

		template<typename T>
		void WriteBody(T& _value, u_int _size = sizeof(T)) { m_data.writeBack(_value, _size); }

		template<typename T>
		void WriteBody(T&& _value, u_int _size = sizeof(T)) { WriteBody(std::forward<T&>(_value), _size); }

		template<typename T>
		void WriteFrontBody(T& _value, u_int _size = sizeof(T)) { m_data.writeFront(_value, _size); }

		template<typename T>
		void WriteFrontBody(T&& _value, u_int _size = sizeof(T)) { WriteFrontBody(std::forward<T&>(_value), _size); }

		template<typename T>
		[[nodiscard]] T Read(u_int _start, u_int _size = sizeof(T)) { return m_data.read<T>(_start, _size); }

		void Clear() { m_data.clear(); }

		[[nodiscard]] u_int Size() const { return m_data.size(); }

		[[nodiscard]] char* Data() const { return m_data.data(); }

		[[nodiscard]] PackageHeader Header() const { return m_header; }

		[[nodiscard]] static Package Parse(char* _data);

	private:
		void Compile(u_int _id);
		
		PackageHeader m_header;
		ByteArray m_data;

		friend class Network::Manager;
	};

}