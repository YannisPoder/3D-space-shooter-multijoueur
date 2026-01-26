#include "Package.h"

namespace Network
{

	Package::Package()
	{
		m_data = ByteArray(PACKAGE_BODY_SIZE);
	}

	Package::Package(const Package& _package)
	{
		m_data = _package.m_data;
		m_header = _package.m_header;
	}

	void Package::WriteHeader(byte _flags)
	{
		m_header.flags = _flags;
	}

	void Package::Compile(u_int _id)
	{
		m_header.packageID = ++PackageHeader::ID;
		m_header.clientID = _id;
		m_header.bodySize = m_data.size();
		m_data.reserve(PACKAGE_BODY_SIZE + PACKAGE_HEADER_SIZE);

		//Compile Header
		char data[PACKAGE_HEADER_SIZE - 8];
		char* altData = data;
		COPY_N_PROGRESS_DEST(altData, &m_header.clientID, sizeof(u_int))
		COPY_N_PROGRESS_DEST(altData, &m_header.packageID, sizeof(u_int))
		COPY_N_PROGRESS_DEST(altData, &m_header.flags, sizeof(byte))
		COPY_N_PROGRESS_DEST(altData, &m_header.bodySize, sizeof(u_int))
		m_data.writeFront(data, PACKAGE_HEADER_SIZE - 8);

		m_header.checksum = Crc32(m_data.data(), m_data.size());
		m_data.writeFront(m_header.checksum);
		m_data.writeFront(m_header.magicNumber);
	}

	Package Package::Parse(char* _data)
	{
		Package package;
		package.m_header = PackageHeader::Parse(_data);
		/*package.WriteBody(*(_data + PACKAGE_HEADER_SIZE), package.m_header.bodySize);*/
		package.WriteBody(_data[0], PACKAGE_HEADER_SIZE); //copie header
		package.WriteBody(_data[PACKAGE_HEADER_SIZE], package.m_header.bodySize); //copie body
		return package;
	}

	Package::PackageHeader Package::PackageHeader::Parse(char* _data)
	{
		PackageHeader header;
		char* buf = _data;

		COPY_N_PROGRESS_SRC(&header.magicNumber, buf, sizeof(u_int))
		COPY_N_PROGRESS_SRC(&header.checksum, buf, sizeof(u_int))
		COPY_N_PROGRESS_SRC(&header.clientID, buf, sizeof(u_int))
		COPY_N_PROGRESS_SRC(&header.packageID, buf, sizeof(u_int))
		COPY_N_PROGRESS_SRC(&header.flags, buf, sizeof(byte))
		COPY_N_PROGRESS_SRC(&header.bodySize, buf, sizeof(u_int))

		return header;
	}

}