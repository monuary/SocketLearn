#pragma once
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#pragma comment(lib,"ws2_32.lib")

#include"Packet.h"					//Winsock First

#include<iostream>
#include<Windows.h>
#include<thread>					//thread
#include<WS2tcpip.h>
#include<atomic>

constexpr int iPort = { 8080 };
constexpr int iPacketSize = { 1024 };

extern std::atomic<bool> atStop;