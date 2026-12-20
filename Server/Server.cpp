#include"Server.h"

std::mutex									Mutex;
std::vector<std::shared_ptr<CLIENT>>		vecClient;

std::mutex									ThreadMutex;
std::condition_variable						ThreadCV;
std::queue<uint64_t>						queueFinished;
std::unordered_map<uint64_t, std::thread>	umapThread;
uint64_t									ullNextID		= {};

std::atomic<bool>							atRunning		= { true };
bool										bStop			= { false };

static void REMOVE(const std::shared_ptr<CLIENT>& client)
{
	std::lock_guard<std::mutex>lock(Mutex);
	std::erase_if(vecClient, [&client](const std::shared_ptr<CLIENT>& current) {return current == client; });
}

static void recvData(std::shared_ptr<CLIENT>client, uint64_t ullID)
{
	SOCKET s = { client->GetSocket() };
	std::string strMessage;
	if (recvPacket(s, strMessage))
	{
		client->SetName(strMessage);
		while (recvPacket(s, strMessage))
		{
			std::lock_guard<std::mutex>lock(Mutex);
			std::cout << std::endl << client->GetName() << " : " << strMessage << std::endl << "Target or exit : ";
		}
	}
	REMOVE(client);
	{
		std::lock_guard<std::mutex>lock(ThreadMutex);
		queueFinished.push(ullID);
	}
	ThreadCV.notify_one();
}

static void CleanThreads()
{
	while (1)
	{
		std::thread finishedThread;
		{
			std::unique_lock<std::mutex>lock(ThreadMutex);
			ThreadCV.wait(lock, []() {return !queueFinished.empty() || (bStop && umapThread.empty()); });	//wait until getting notification and ThreadMutex
			if (queueFinished.empty())
			{
				if (umapThread.empty())
					break;
				else continue;
			}
			uint64_t ullID = { queueFinished.front() };
			queueFinished.pop();
			auto it = umapThread.find(ullID);
			if (it != umapThread.end())
			{
				finishedThread = std::move(it->second);
				umapThread.erase(it);
			}
		}
		if (finishedThread.joinable())
			finishedThread.join();
	}
}

static void ACCEPT(SOCKET server) //accept Client
{ 
	while (atRunning.load())
	{
		fd_set readSet;
		FD_ZERO(&readSet);
		FD_SET(server, &readSet);
		timeval time{};
		time.tv_usec = { 100000 };
		int iSelect = { select(0,&readSet,nullptr,nullptr,&time) };	//until 100ms or get client
		if (iSelect == SOCKET_ERROR)
		{
			std::cout << "select error : " << WSAGetLastError() << std::endl;
			break;
		}
		if (!atRunning.load())
			break;
		if (!iSelect)
			continue;
		auto client = std::make_shared<CLIENT>();
		SOCKET socket = accept(server, reinterpret_cast<SOCKADDR*>(client->GetAddrPtr()), client->GetSizePtr());
		if (socket == INVALID_SOCKET)
		{
			if (atRunning.load())
				std::cout << "accept error : " << WSAGetLastError() << std::endl;
			break;
		}
		if (!atRunning.load())
		{
			std::cout << "Socket is not Running" << std::endl;
			closesocket(socket);
			break;
		}
		client->SetSocket(socket);
		{
			std::lock_guard<std::mutex>lock(Mutex);
			vecClient.push_back(client);
		}
		{
			std::lock_guard<std::mutex>lock(ThreadMutex);
			uint64_t ullID = { ullNextID++ };
			std::thread RT(recvData, client, ullID);
			umapThread.emplace(ullID, std::move(RT));
		}
	}
}

static void Shutdown()
{
	std::vector<std::shared_ptr<CLIENT>>vec;
	{
		std::lock_guard<std::mutex>lock(Mutex);
		vec = { vecClient };
	}
	for (const auto& client : vec)
		shutdown(client->GetSocket(), SD_BOTH);
}

int main()
{
	WSADATA wsa;
	if (WSAStartup(MAKEWORD(2, 2), &wsa))
	{
		std::cout << "WSAStartup Error" << std::endl;
		return 1;
	}

	SOCKET server = { socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) };
	if (server == INVALID_SOCKET)
	{
		std::cout << "Socket Error" << std::endl;
		WSACleanup();
		return 1;
	}

	SOCKADDR_IN addr = {};
	addr.sin_addr.s_addr = { htonl(INADDR_ANY) };					// connect with any approach
	addr.sin_port = { htons(iPort) };
	addr.sin_family = { AF_INET };

	bind(server, (SOCKADDR*)&addr, sizeof addr);					// set IP and Port
	listen(server, SOMAXCONN);										// make this socket server

	std::thread CT(CleanThreads);									//CleanThread
	std::thread AT(ACCEPT, server);									//AcceptThread
	
	std::string strName, strMessage;
	while (1)	//message to a Client
	{
		std::cout << "Target or exit : ";
		std::cin >> strName;
		if ("exit" == strName)
			break;
		std::shared_ptr<CLIENT>target;					//save client until send message
		{
			std::lock_guard<std::mutex>lock(Mutex);
			for (const auto& client : vecClient)
				if (client->GetName() == strName)
				{
					target = { client };
					break;
				}
		}
		if (!target)
		{
			std::cout << "No Target" << std::endl;
			continue;
		}
		std::cout << "Message : ";
		std::getline(std::cin >> std::ws, strMessage);
		strMessage += '\n';
		if (!sendPacket(target->GetSocket(), strMessage))
			std::cout << "Send error : " << WSAGetLastError() << std::endl;
	}

	atRunning.store(false);
	if (AT.joinable())
		AT.join();
	closesocket(server);
	Shutdown();
	{
		std::lock_guard<std::mutex>lock(ThreadMutex);
		bStop = { true };
	}
	ThreadCV.notify_all();
	if (CT.joinable())
		CT.join();
	WSACleanup();
}