#include "Package.h"

namespace Network
{

	Package::Package()
	{
		_data = ByteArray(1024);
	}

	Package::Package(const Package& package)
	{
		_data = package._data;
		_header = package._header;
	}

	void Package::writeHeader(byte flags)
	{
		_header.flags = flags;
	}

	void Package::compile(u_int ID)
	{
		_header.clientID = ID;
		_header.bodySize = _data.size();
		_data.reserve(1024 + sizeof(PackageHeader));
		char* data[16];
		memcpy(data, &_header.clientID, 16);
		_data.writeFront(data, 16);
		_header.checksum = crc32(_data.data(), _data.size());
		_data.writeFront(_header, 8);
	}

	Package Package::Parse(char* data)
	{
		Package package;
		memcpy(&package._header, data, sizeof(PackageHeader));
		package.writeBody(*(data + sizeof(PackageHeader)), package._header.bodySize);
		return package;
	}

}