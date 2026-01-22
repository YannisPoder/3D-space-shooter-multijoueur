#include "Dispatcher.h"

namespace Network
{

	void Dispatcher::sendMessage(int id, Message* msg, sockaddr_in addr)
	{
		Network::Package package = messageType[id]->Serialize(msg);
		package.writeFrontBody(id);

		manager.SendPackage(package, addr);
	}

	void Dispatcher::Update()
	{
		std::pair<sockaddr_in, Package> pair;
		while (manager.Pull(pair))
		{
			Dispatch(pair.first, pair.second);
		}
	}

	Dispatcher::~Dispatcher()
	{
		for (int i = 0; i < messageType.size(); ++i)
			delete messageType[i];

		messageType.clear();
	}

	void Dispatcher::Dispatch(sockaddr_in& addr, Package& package)
	{
		size_t id;
		memcpy(package.data(), &id, sizeof(size_t));

		if (id >= messageType.size())
			return;

		Message* msg = messageType[id]->Deserialize(package);

		messageType[id]->callback(msg);
	}


}