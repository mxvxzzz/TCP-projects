#include <stdio.h>
#include <winsock2.h>

#define RCVBUFSIZE 32
#define MAXPENDING 5

void HandleTCPClient(int clntSocket);

int main() {
    WSADATA wsaData;
    int servSock, clntSock;
    struct sockaddr_in echoServAddr, echoClntAddr;
    unsigned short echoServPort = 7; 
    int clntLen;
    int iResult;

    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed: %d\n", iResult);
        return 1;
    }
    
    servSock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (servSock < 0) {
        printf("erreur creation socket : %d\n", servSock);
        WSACleanup();
        return 1;
    }

    memset(&echoServAddr, 0, sizeof(echoServAddr));
    echoServAddr.sin_family = AF_INET;
    echoServAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    echoServAddr.sin_port = htons(echoServPort);

    iResult = bind(servSock, (struct sockaddr *)&echoServAddr, sizeof(echoServAddr));
    if (iResult != 0) {
        printf("erreur bind : %d\n", iResult);
        closesocket(servSock);
        WSACleanup();
        return 1;
    }
    
    // ecoutee
    iResult = listen(servSock, MAXPENDING);
    if (iResult != 0) {
        printf("erreur listen : %d\n", iResult);
        closesocket(servSock);
        WSACleanup();
        return 1;
    }
    
    // attendre un client
    while (1) {
        clntLen = sizeof(echoClntAddr);
        clntSock = accept(servSock, (struct sockaddr *)&echoClntAddr, &clntLen);
        if (clntSock < 0) {
            printf("erreur accept : %d\n", clntSock);
            closesocket(servSock);
            WSACleanup();
            return 1;
        }
        printf("client connecte depuis : %s\n", inet_ntoa(echoClntAddr.sin_addr));
        HandleTCPClient(clntSock);
    }
    closesocket(servSock);
    WSACleanup();
    return 0;
}

void HandleTCPClient(int clntSocket) {
    char echoBuffer[RCVBUFSIZE];
    int recvMsgSize;

    // eecevoir un message du client
    recvMsgSize = recv(clntSocket, echoBuffer, RCVBUFSIZE, 0);
    if (recvMsgSize < 0) {
        closesocket(clntSocket);
        return;
    }
    while (recvMsgSize > 0) {

        echoBuffer[recvMsgSize] = '\0';
        printf("message recu : %s\n", echoBuffer);

        if (send(clntSocket, echoBuffer, recvMsgSize, 0) != recvMsgSize) {
            printf("erreur send.\n");
            break;
        }
        recvMsgSize = recv(clntSocket, echoBuffer, RCVBUFSIZE, 0);
        if (recvMsgSize < 0) {
            printf("erreur recv.\n");
            break;
        }
    }
    closesocket(clntSocket);
}

