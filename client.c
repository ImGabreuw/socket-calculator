#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 9002
#define MAX_MESSAGE_SIZE 1024

// Variável global para controlar o estado da conexão
int connected = 1;

// Função para enviar solicitação de conexão ao servidor
int connect_to_server()
{
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (client_socket < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    int connection_status = connect(client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));

    if (connection_status < 0)
    {
        perror("Connection to server failed");
        close(client_socket);
        exit(EXIT_FAILURE);
    }

    return client_socket;
}

// Função para tratar o recebimento de mensagens do servidor (executa em thread separada)
void *receive_messages(void *arg)
{
    int client_socket = *(int *)arg;
    char server_response[MAX_MESSAGE_SIZE];

    while (connected)
    {
        memset(server_response, 0, sizeof(server_response));

        ssize_t bytes_received = recv(client_socket, server_response, sizeof(server_response) - 1, 0);

        if (bytes_received <= 0)
        {
            if (connected)
            {
                printf("\nConnection to server lost.\n");
                connected = 0;
            }
            break;
        }

        printf("%s", server_response);
        fflush(stdout);
    }

    pthread_exit(NULL);
}

// Função para enviar mensagens para o servidor
void send_message(int client_socket, const char *message)
{
    if (send(client_socket, message, strlen(message), 0) < 0)
    {
        perror("Failed to send message");
        connected = 0;
    }
}

int main(void)
{
    int client_socket = connect_to_server();

    printf("Connected to chat server!\n");

    // Receber mensagem de boas-vindas
    char server_message[MAX_MESSAGE_SIZE];
    memset(server_message, 0, sizeof(server_message));
    recv(client_socket, server_message, sizeof(server_message) - 1, 0);
    printf("%s", server_message);

    // Criar thread para receber mensagens do servidor
    pthread_t receive_thread;
    if (pthread_create(&receive_thread, NULL, receive_messages, &client_socket) != 0)
    {
        perror("Failed to create receive thread");
        close(client_socket);
        exit(EXIT_FAILURE);
    }

    // Loop principal para ler input do usuário
    char input[MAX_MESSAGE_SIZE];
    while (connected)
    {
        if (fgets(input, sizeof(input), stdin) != NULL)
        {
            // Remove quebra de linha
            input[strcspn(input, "\n")] = '\0';

            if (strlen(input) > 0)
            {
                send_message(client_socket, input);

                // Se o usuário digitou /quit, sair do loop
                if (strcmp(input, "/quit") == 0)
                {
                    connected = 0;
                    break;
                }
            }
        }
    }

    // Aguardar thread de recebimento terminar
    pthread_join(receive_thread, NULL);

    close(client_socket);
    printf("Disconnected from server.\n");

    return EXIT_SUCCESS;
}
