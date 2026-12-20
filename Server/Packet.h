#pragma once
#include<WinSock2.h>
#include<cstdint>
#include<string>

constexpr uint32_t uiMaxPacketSize = { 4096 };

inline bool sendAll(SOCKET socket, const char* szBuffer, int iSize)
{
	int iSent = { 0 };
	while (iSent < iSize)
	{
		int iResult = { send(socket,szBuffer + iSent,iSize - iSent,0) };
		if (iResult <= 0)
			return false;
		iSent += iResult;
	}
	return true;
}

inline bool recvAll(SOCKET socket, char* szBuffer, int iSize)
{
	int iReceived = { 0 };
	while (iReceived < iSize)
	{
		int iResult = { recv(socket,szBuffer + iReceived,iSize - iReceived,0) };
		if (iResult <= 0)
			return false;
		iReceived += iResult;
	}
	return true;
}

inline bool sendPacket(SOCKET socket, const std::string& strMessage)
{
	if (strMessage.size() > uiMaxPacketSize)
		return false;
	uint32_t uiNSize = { htonl(static_cast<uint32_t>(strMessage.size())) };
	if (!sendAll(socket, reinterpret_cast<const char*>(&uiNSize), sizeof(uiNSize)))
		return false;
	return sendAll(socket, strMessage.data(), static_cast<int>(strMessage.size()));
}

inline bool recvPacket(SOCKET socket, std::string& out)
{
	uint32_t uiNSize = {};
	if (!recvAll(socket, reinterpret_cast<char*>(&uiNSize), sizeof(uiNSize)))
		return false;
	uint32_t uiSize = { ntohl(uiNSize) };
	if (uiSize > uiMaxPacketSize)
		return false;
	out.resize(uiSize);
	if (!uiSize)
		return true;
	return recvAll(socket, out.data(), static_cast<int>(uiSize));
}