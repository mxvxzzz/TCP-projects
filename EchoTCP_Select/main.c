#include <stdio.h>
#include <winsock2.h>
#include <time.h>
#include <string.h>


int main() {
    WSADATA wsa;
    SOCKET serveur, sock_array[FD_SETSIZE];

    struct sockaddr_in serveur_addr, client_addr;
    int client_len;
    fd_set readfds;
    int i, max_socket, activity, new_socket;
    char buffer[1024];
    int recu;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("erreur WSAStartup : %d\n", WSAGetLastError());
        return 1;
    }
    serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (serveur == INVALID_SOCKET) {
        printf("erreur creation socket : %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    serveur_addr.sin_family = AF_INET;
    serveur_addr.sin_addr.s_addr = INADDR_ANY;
    serveur_addr.sin_port = htons(12345);

    if (bind(serveur, (struct sockaddr*)&serveur_addr, sizeof(serveur_addr)) == SOCKET_ERROR) {
        printf("erreur bind : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    
    if (listen(serveur, 5) == SOCKET_ERROR) {
        printf("erreur listen : %d\n", WSAGetLastError());
        closesocket(serveur);
        WSACleanup();
        return 1;
    }
    for (i = 0; i < FD_SETSIZE; i++) {
        sock_array[i] = 0;
    }

    sock_array[0] = serveur;

    while (1) {
        FD_ZERO(&readfds);
        max_socket = 0;
        for (i = 0; i < FD_SETSIZE; i++) {
            if (sock_array[i] > 0) {
                FD_SET(sock_array[i], &readfds);
                if (sock_array[i] > max_socket) {
                    max_socket = sock_array[i];
                }
            }
        }
        activity = select(max_socket + 1, &readfds, NULL, NULL, NULL);
        if (activity == SOCKET_ERROR) {
            printf("erreur select : %d\n", WSAGetLastError());
            break;
        }
        for (i = 0; i < FD_SETSIZE; i++) {
            if (sock_array[i] > 0 && FD_ISSET(sock_array[i], &readfds)) {
                if (sock_array[i] == serveur) {
                    // nouveau client arrive
                    client_len = sizeof(client_addr);
                    new_socket = accept(serveur, (struct sockaddr*)&client_addr, &client_len);
                    if (new_socket != INVALID_SOCKET) {
                        for (int j = 0; j < FD_SETSIZE; j++) {
                            if (sock_array[j] == 0) {
                                sock_array[j] = new_socket;
                                break;
                            }
                        }
                    }
                }
                /*
                else {
                    // client existant envoie un message
                    recu = recv(sock_array[i], buffer, sizeof(buffer), 0);
                    if (recu <= 0) {
                        closesocket(sock_array[i]);
                        sock_array[i] = 0;
                    } else {
                        buffer[recu] = '\0';
                        send(sock_array[i], buffer, recu, 0);
                    }
                }
                */
                else {
                    recu = recv(sock_array[i], buffer, sizeof(buffer), 0);
                    if (recu <= 0) {
                        closesocket(sock_array[i]);
                        sock_array[i] = 0;
                    } else {
                        char response[1024];
                        buffer[recu] = '\0';
                        if (strcmp(buffer, "PING") == 0) {
                            strcpy(response, "PONG");
                        } else if (strcmp(buffer, "TIME") == 0) {
                            time_t currentTime = time(NULL);
                            struct tm* localTime = localtime(&currentTime);
                            strftime(response, sizeof(response), "%H:%M:%S", localTime);
                        } else if (strcmp(buffer, "DATE") == 0) {
                            time_t currentTime = time(NULL);
                            struct tm* localTime = localtime(&currentTime);
                            strftime(response, sizeof(response), "%d/%m/%Y", localTime);
                        } else if (strcmp(buffer, "HELLO") == 0) {
                            strcpy(response, "Hi, client!");
                        } else if (strcmp(buffer, "BYE") == 0) {
                            strcpy(response, "Goodbye, client!");
                        } else {
                            strcpy(response, buffer); 
                        }
                        send(sock_array[i], response, strlen(response), 0);
                    }
                }

            }
        }
    }
    closesocket(serveur);
    WSACleanup();
    return 0;
}
