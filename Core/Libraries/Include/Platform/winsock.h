#pragma once

#include "Win32Compat.h"

#include <sys/socket.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>

typedef int SOCKET;
typedef unsigned long u_long;
typedef unsigned short u_short;
typedef struct hostent HOSTENT;
typedef struct hostent* LPHOSTENT;


static const int SOCKET_ERROR = -1;
static const int INVALID_SOCKET = -1;

struct WSADATA
{
    WORD wVersion;
    WORD wHighVersion;
    char szDescription[257];
    char szSystemStatus[129];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char* lpVendorInfo;
};

inline int WSAStartup(WORD, WSADATA*) { return 0; }
inline int WSACleanup() { return 0; }
inline int WSAGetLastError() { return errno; }
inline int closesocket(SOCKET socket) { return close(socket); }
inline int ioctlsocket(SOCKET socket, long command, u_long* argument)
{
    return ioctl(socket, command, argument);
}
inline int WSAAsyncSelect(SOCKET, HWND, unsigned int, long) { return 0; }
inline int WSAIoctl(SOCKET, DWORD, void*, DWORD, void*, DWORD, DWORD*, void*, void*) { return -1; }
inline int __WSAFDIsSet(SOCKET socket, fd_set* set) { return FD_ISSET(socket, set); }
#define WSAFDIsSet __WSAFDIsSet

static const int WSAEWOULDBLOCK = EWOULDBLOCK;
static const int WSAEINPROGRESS = EINPROGRESS;
static const int WSAEALREADY = EALREADY;
static const int WSAENOTSOCK = ENOTSOCK;
static const int WSAEDESTADDRREQ = EDESTADDRREQ;
static const int WSAEMSGSIZE = EMSGSIZE;
static const int WSAEPROTOTYPE = EPROTOTYPE;
static const int WSAENOPROTOOPT = ENOPROTOOPT;
static const int WSAEPROTONOSUPPORT = EPROTONOSUPPORT;
static const int WSAESOCKTNOSUPPORT = ESOCKTNOSUPPORT;
static const int WSAEOPNOTSUPP = EOPNOTSUPP;
static const int WSAEAFNOSUPPORT = EAFNOSUPPORT;
static const int WSAEADDRINUSE = EADDRINUSE;
static const int WSAEADDRNOTAVAIL = EADDRNOTAVAIL;
static const int WSAENETDOWN = ENETDOWN;
static const int WSAENETUNREACH = ENETUNREACH;
static const int WSAENETRESET = ENETRESET;
static const int WSAECONNABORTED = ECONNABORTED;
static const int WSAECONNRESET = ECONNRESET;
static const int WSAENOBUFS = ENOBUFS;
static const int WSAEISCONN = EISCONN;
static const int WSAENOTCONN = ENOTCONN;
static const int WSAETIMEDOUT = ETIMEDOUT;
static const int WSAECONNREFUSED = ECONNREFUSED;
static const int WSAEHOSTUNREACH = EHOSTUNREACH;
static const int WSAEINVAL = EINVAL;
static const int WSAEINTR = EINTR;
static const int WSAEACCES = EACCES;
static const int WSAEFAULT = EFAULT;
static const int WSAEMFILE = EMFILE;

inline int recvfrom(SOCKET socket, void* buffer, int length, int flags, struct sockaddr* address, int* addressLength)
{
    socklen_t size = addressLength != nullptr ? (socklen_t)*addressLength : 0;
    const int result = (int)::recvfrom(socket, buffer, (size_t)length, flags, address, addressLength != nullptr ? &size : nullptr);
    if (addressLength != nullptr)
        *addressLength = (int)size;
    return result;
}
inline int recvfrom(SOCKET socket, void* buffer, int length, int flags, struct sockaddr* address, std::nullptr_t)
{
    return (int)::recvfrom(socket, buffer, (size_t)length, flags, address, (socklen_t*)nullptr);
}
inline int getsockopt(SOCKET socket, int level, int option, void* value, int* length)
{
    socklen_t size = length != nullptr ? (socklen_t)*length : 0;
    const int result = ::getsockopt(socket, level, option, value, length != nullptr ? &size : nullptr);
    if (length != nullptr)
        *length = (int)size;
    return result;
}
inline int sendto(SOCKET socket, const void* buffer, int length, int flags, const struct sockaddr* address, int addressLength)
{
    return (int)::sendto(socket, buffer, (size_t)length, flags, address, (socklen_t)addressLength);
}
inline int getsockname(SOCKET socket, struct sockaddr* address, int* addressLength)
{
    socklen_t size = addressLength != nullptr ? (socklen_t)*addressLength : 0;
    const int result = ::getsockname(socket, address, addressLength != nullptr ? &size : nullptr);
    if (addressLength != nullptr)
        *addressLength = (int)size;
    return result;
}
