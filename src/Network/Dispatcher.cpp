#include "Dispatcher.h"

namespace Network
{
	Package Dispatcher::CreatePackage(size_t id, Message* msg)
	{
		Network::Package package = messageType[id]->Serialize(msg);
		package.writeFrontBody(id);

		return package;
	}

	void Dispatcher::Dispatch(std::vector<std::pair<Address, Package>>& packages)
	{
		while (packages.empty() == false)
		{
			std::pair<Address, Package> pair = packages.back();
			packages.pop_back();
			Dispatch(pair);
		}
	}

	Dispatcher::~Dispatcher()
	{
		for (int i = 0; i < messageType.size(); ++i)
			delete messageType[i];

		messageType.clear();
	}

	void Dispatcher::Dispatch(std::pair<Address, Package>& pair)
	{
		size_t id;
		memcpy(&id, pair.second.data(), sizeof(size_t));

		if (id >= messageType.size())
			return;

		Message* msg = messageType[id]->Deserialize(pair.second);

		if (messageType[id]->callback != nullptr)
			messageType[id]->callback(pair.first, msg);

		delete msg;
	}
}