#pragma once
#pragma comment(lib,"ws2_32.lib")						//linker

#include"Packet.h"										//Winsock First

#include<iostream>
#include<Windows.h>
#include<vector>										
#include<queue>
#include<unordered_map>
#include<thread>										//thread
#include<mutex>											//mutex
#include<memory>										//shared_ptr
#include<algorithm>										//remove
#include<atomic>										//thread finish
#include<condition_variable>							

class CLIENT											//structure is better
{
public:
	CLIENT() = default;
	~CLIENT() { if (Client != INVALID_SOCKET)closesocket(Client); }
	CLIENT(const CLIENT&)				= delete;		//closesocket
	CLIENT& operator=(const CLIENT&)	= delete;
public:
	SOCKET GetSocket()const			{ return Client; }
	SOCKADDR_IN* GetAddrPtr()		{ return&ClientAddr; }
	int* GetSizePtr()				{ return&iClientSize; }
	std::string GetName()const
	{
		std::lock_guard<std::mutex>lock(mutName);
		return strClientName;
	}
public:
	void SetSocket(SOCKET socket)	{ Client = socket; }
	void SetName(const std::string& strName)
	{
		std::lock_guard<std::mutex>lock(mutName);
		strClientName = strName;
	}
private:
	SOCKET Client				= { INVALID_SOCKET };				//not default
	SOCKADDR_IN ClientAddr		= {};
	int iClientSize				= { sizeof ClientAddr };
	std::string strClientName	= {};
	mutable std::mutex mutName	= {};
};

constexpr int										iPort			= { 8080 };	//port address
constexpr int										iPacketSize		= { 1024 };

extern std::mutex									Mutex;
extern std::vector<std::shared_ptr<CLIENT>>			vecClient;

extern std::mutex									ThreadMutex;
extern std::condition_variable						ThreadCV;
extern std::queue<uint64_t>							queueFinished;
extern std::unordered_map<uint64_t, std::thread>	umapThread;
extern uint64_t										ullNextID;

extern std::atomic<bool>							atRunning;
extern bool											bStop;