#include <iostream>
#include "Network.h"

struct TextMessage : Network::Message
{
	char buffer[15] = "Message test.";

	Network::Package Serialize(Network::Message* msg) override
	{
		Network::Package package;
		package.writeBackBody(buffer, 15);
		package.writeHeader(Network::Package::FLAGS::QUESTION);

		return std::move(package);
	}

	Network::Message* Deserialize(Network::Package& package) override
	{
		TextMessage* msg = new TextMessage();
		memcpy(msg->buffer, package.data() + 8, 15);

		return msg;
	}
};

void CallBack(Network::Address addr, Network::Message* msg)
{
	TextMessage* textMsg = (TextMessage*)msg;

	std::cout << textMsg->buffer << std::endl;
}

int main()
{
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	Network::Manager manager;
	Network::Dispatcher dispatcher;
	dispatcher.RegisterMessageType<TextMessage>(CallBack);

	Network::Address addr("0.0.0.0", 1888);
	manager.Bind(addr);

	while (true)
	{
		manager.Update();
		std::pair<Network::Address, Network::Package> pair;
		while (manager.Pull(pair))
		{
			dispatcher.Dispatch(pair);
		}
		Sleep(100);
	}

	return 0;
}

