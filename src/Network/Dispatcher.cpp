#include "Dispatcher.h"

namespace Network
{
	void Dispatcher::Dispatch(std::vector<std::pair<Address, Package>>& _packages)
	{
		while (_packages.empty() == false)
		{
			std::pair<Address, Package> pair = _packages.back();
			_packages.pop_back();
			Dispatch(pair);
		}
	}

	void Dispatcher::Dispatch(std::pair<Address, Package>& _pair)
	{
		MessageId id;
		memcpy(&id, _pair.second.Data(), sizeof(MessageId));

		if (m_messageType.contains(id) == false)
			return;

		Message* msg = m_messageType[id].message->Deserialize(_pair.second);

		if (m_messageType[id].callback != nullptr)
			m_messageType[id].callback(_pair.first, msg);

		delete msg;
	}

	Dispatcher::~Dispatcher()
	{
		for (auto it = m_messageType.begin(); it != m_messageType.end(); ++it)
			delete it->second.message;

		m_messageType.clear();
	}
}