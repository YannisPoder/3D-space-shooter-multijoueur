#pragma once
#include "Network.h"
#include <vector>
#include <functional>

namespace Network
{
	struct Message
	{
		virtual Package Serialize(Message* msg) = 0;
		virtual Message* Deserialize(Package& package) = 0;

		std::function<void(Message*)> callback;
	};

	class Dispatcher
	{
		void sendMessage(int id, Message* msg, sockaddr_in addr)
		{
			Network::Package package = messageType[id]->Serialize(msg);
			package.writeFrontBody(id);

			manager.SendPackage(package, addr);
		}

		template<typename M>
		void RegisterMessageType()
		{
			static_assert(std::is_base_of<Message, M>::value, "M should derived from Message");

			messageType.push_back(new M())
		}

		void Update()
		{
			std::pair<sockaddr_in, Package> pair;
			while (manager.Pull(pair))
			{
				Dispatch(pair.first, pair.second);
			}
		}

		~Dispatcher()
		{
			for (int i = 0; i < messageType.size(); ++i)
				delete messageType[i];

			messageType.clear();
		}

	private:
		void Dispatch(sockaddr_in& addr, Package& package)
		{
			Message* msg;

			size_t id;
			memcpy(package.data(), &id, sizeof(size_t));

			msg = messageType[id]->Deserialize(package);

			messageType[id]->callback(msg);
		}

		std::vector<Message*> messageType;

		Manager manager;
	};

}
