#include"Client.h"

std::atomic<bool> atStop = { false };

static void recvData(SOCKET s)
{
	std::string strMessage;
	while (recvPacket(s, strMessage))
		std::cout << std::endl << "Server : " << strMessage << "Message or exit : " << std::endl;
	std::cout << "Server disconnected" << std::endl;
	atStop.store(true);
}

int main()
{
	std::string strName, strIP;
	std::cout << "Name : ";
	std::getline(std::cin, strName);
	std::cout << "IP : ";
	std::getline(std::cin, strIP);

	WSADATA wsa{};
	if (WSAStartup(MAKEWORD(2, 2), &wsa))							// start Winsock
	{
		std::cout << "WSAStartup Error" << std::endl;
		return 1;
	}

	SOCKET server = { socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) };	// make socket which is IPv4, stream, tcp protocol
	if (server == INVALID_SOCKET)
	{
		std::cout << "Socket Error" << std::endl;
		WSACleanup();
		return 1;
	}

	SOCKADDR_IN addr{};
	addr.sin_port = { htons(iPort) };								// What program
	addr.sin_family = { AF_INET };									// IPv4
	if (inet_pton(AF_INET, strIP.c_str(), &addr.sin_addr) != 1)
	{
		std::cout << "Invalid IP" << std::endl;
		closesocket(server);
		WSACleanup();
		return 1;
	}

	// TCP : connect -> send/recv
	// Socket : handle in TCP/IP

	if (connect(server, reinterpret_cast<SOCKADDR*>(&addr), sizeof(addr)) == SOCKET_ERROR)
	{
		std::cout << "Connect error : " << WSAGetLastError() << std::endl;
		closesocket(server);
		WSACleanup();
		return 1;
	}

	if (!sendPacket(server, strName))
	{
		std::cout << "Failed to send name " << std::endl;
		closesocket(server);
		WSACleanup();
		return 1;
	}

	std::thread RT(recvData, server);	//RecvThread
	
	std::string strMessage;

	while (!atStop.load())
	{
		std::cout << "Message or exit : ";
		if (!getline(std::cin, strMessage))
			break;
		if (strMessage == "exit")
			break;
		if (!sendPacket(server, strMessage))
			break;
	}
	shutdown(server, SD_BOTH);
	if (RT.joinable())
		RT.join();
	closesocket(server);
	WSACleanup();
}