#include <iostream>
#include "Network.h"

struct TextMessage : Network::MessageBase<TextMessage>
{
	char buffer[15] = "Message test.";

	Network::Package Serialize(Network::Message* msg) override
	{
		Network::Package package;
		package.writeBody(buffer, 15);
		package.writeHeader(Network::Package::FLAGS::QUESTION);

		return std::move(package);
	}

	Network::Message* Deserialize(Network::Package& package) override
	{
		TextMessage* msg = new TextMessage();
		memcpy(msg->buffer,package.data() + 8, 15);

		return msg;
	}
};

int main()
{
	Sleep(1000);
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);

	Network::Manager manager;
	Network::Dispatcher dispatcher;
	dispatcher.RegisterMessageType<TextMessage>();

	Network::Address sendAddr("127.0.0.1", 1888);

	while(true)
	{
		manager.Update();
		TextMessage msg;
		Network::Package package = dispatcher.CreatePackage(&msg);
		manager.SendPackage(package, sendAddr);
	}

	WSACleanup();

	return 0;
}