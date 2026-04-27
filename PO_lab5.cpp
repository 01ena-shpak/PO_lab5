#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

std::string readFile(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
    {
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

std::string getRequestPath(const std::string& request)
{
    std::istringstream requestStream(request);

    std::string method;
    std::string path;
    std::string protocol;

    requestStream >> method >> path >> protocol;

    return path;
}

int main()
{
    WSADATA wsaData;

    int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (startupResult != 0)
    {
        std::cerr << "WSAStartup failed. Error: " << startupResult << std::endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed. Error: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    int bindResult = bind(serverSocket, (sockaddr*)&serverAddress, sizeof(serverAddress));

    if (bindResult == SOCKET_ERROR)
    {
        std::cerr << "Bind failed. Error: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int listenResult = listen(serverSocket, SOMAXCONN);

    if (listenResult == SOCKET_ERROR)
    {
        std::cerr << "Listen failed. Error: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "HTTP server started on port " << PORT << std::endl;
    std::cout << "Waiting for clients..." << std::endl;

    while (true)
    {
        sockaddr_in clientAddress;
        int clientAddressSize = sizeof(clientAddress);

        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddress, &clientAddressSize);

        if (clientSocket == INVALID_SOCKET)
        {
            std::cerr << "Accept failed. Error: " << WSAGetLastError() << std::endl;
            continue;
        }

        char clientIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddress.sin_addr, clientIp, INET_ADDRSTRLEN);

        std::cout << "\nClient connected: "
            << clientIp << ":"
            << ntohs(clientAddress.sin_port)
            << std::endl;

        char buffer[4096];

        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived > 0)
        {
            buffer[bytesReceived] = '\0';

            std::string request(buffer);

            std::cout << "----- HTTP REQUEST -----" << std::endl;
            std::cout << request << std::endl;
            std::cout << "------------------------" << std::endl;

            std::string path = getRequestPath(request);

            std::string filePath;

            if (path == "/" || path == "/index.html")
            {
                filePath = "www/index.html";
            }
            else if (path == "/page2.html")
            {
                filePath = "www/page2.html";
            }
            else
            {
                filePath = "www/index.html";
            }

            std::string html = readFile(filePath);

            if (html.empty())
            {
                html = "<h1>File not found</h1>";
            }

            std::string response =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/html\r\n"
                "Content-Length: " + std::to_string(html.size()) + "\r\n"
                "\r\n" +
                html;

            std::cout << "Requested path: " << path << std::endl;
            std::cout << "Returned file: " << filePath << std::endl;

            send(clientSocket, response.c_str(), response.size(), 0);
        }
        else
        {
            std::cout << "No data received." << std::endl;
        }

        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}