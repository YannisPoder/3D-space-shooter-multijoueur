#include "Dispatcher.h"

namespace Network
{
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
		for (auto it = messageType.begin(); it != messageType.end(); ++it)
			delete it->second.message;

		messageType.clear();
	}

	void Dispatcher::Dispatch(std::pair<Address, Package>& pair)
	{
		MessageId id;
		memcpy(&id, pair.second.Data(), sizeof(MessageId));

		if (messageType.contains(id) == false)
			return;

		Message* msg = messageType[id].message->Deserialize(pair.second);

		if (messageType[id].callback != nullptr)
			messageType[id].callback(pair.first, msg);

		delete msg;
	}
}