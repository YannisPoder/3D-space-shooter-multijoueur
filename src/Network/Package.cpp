#include "Package.h"

namespace Network
{

	Package::Package()
	{
		m_data = ByteArray(1024);
	}

	Package::Package(const Package& _package)
	{
		m_data = _package.m_data;
		m_header = _package.m_header;
	}

	void Package::writeHeader(byte _flags)
	{
		m_header.flags = _flags;
	}

	void Package::compile(u_int _id)
	{
		m_header.clientID = _id;
		m_header.bodySize = m_data.size();
		m_data.reserve(1024 + sizeof(PackageHeader));
		char* data[16];
		memcpy(data, &m_header.clientID, 16);
		m_data.writeFront(data, 16);
		m_header.checksum = crc32(m_data.data(), m_data.size());
		m_data.writeFront(m_header, 8);
	}

	Package Package::Parse(char* _data)
	{
		Package package;
		memcpy(&package.m_header, _data, sizeof(PackageHeader));
		package.writeBody(*(_data + sizeof(PackageHeader)), package.m_header.bodySize);
		return package;
	}

}