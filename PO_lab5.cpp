#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <thread>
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

void handleClient(SOCKET clientSocket, sockaddr_in clientAddress)
{
    char clientIp[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &clientAddress.sin_addr, clientIp, INET_ADDRSTRLEN);

    std::cout << "\nClient connected: "
        << clientIp << ":"
        << ntohs(clientAddress.sin_port)
        << " in thread "
        << std::this_thread::get_id()
        << std::endl;

    char buffer[4096];

    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (bytesReceived > 0)
    {
        buffer[bytesReceived] = '\0';

        std::string request(buffer);

        std::cout << "----- HTTP REQUEST -----\n"
            << request
            << "------------------------\n";

        std::string path = getRequestPath(request);

        std::string filePath;
        std::string statusLine;

        if (path == "/" || path == "/index.html")
        {
            filePath = "www/index.html";
            statusLine = "HTTP/1.1 200 OK\r\n";
        }
        else if (path == "/page2.html")
        {
            filePath = "www/page2.html";
            statusLine = "HTTP/1.1 200 OK\r\n";
        }
        else
        {
            filePath = "";
            statusLine = "HTTP/1.1 404 Not Found\r\n";
        }

        std::string html;

        if (!filePath.empty())
        {
            html = readFile(filePath);
        }

        if (html.empty())
        {
            html =
                "<html>"
                "<head><title>404</title></head>"
                "<body><h1>404 Not Found</h1></body>"
                "</html>";
        }

        std::string response =
            statusLine +
            "Content-Type: text/html\r\n"
            "Content-Length: " + std::to_string(html.size()) + "\r\n"
            "\r\n" +
            html;

        std::cout << "Requested path: " << path << std::endl;
        std::cout << "Response: "
            << (statusLine.find("404") != std::string::npos ? "404" : "200")
            << std::endl;

        send(clientSocket, response.c_str(), response.size(), 0);
    }

    closesocket(clientSocket);
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR)
    {
        std::cerr << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen failed\n";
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
            std::cerr << "Accept failed\n";
            continue;
        }

        std::thread clientThread(handleClient, clientSocket, clientAddress);
        clientThread.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}