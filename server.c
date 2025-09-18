#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>

#define MAX_MESSAGE_SIZE 1024
#define PORT 9002
#define MAX_USERS_CONNECTED 5

typedef struct Client
{
    int client_socket;
    struct Client *next;
} Client;

Client *clients = NULL;
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

void add_user(int client_socket)
{
    pthread_mutex_lock(&clients_mutex);

    Client *new_user = (Client *)malloc(sizeof(Client));

    new_user->client_socket = client_socket;

    if (clients == NULL)
    {
        clients = new_user;
        new_user->next = NULL;
    }
    else
    {
        Client *current = clients;
        while (current->next != NULL)
        {
            current = current->next;
        }
        current->next = new_user;
        new_user->next = NULL;
    }

    pthread_mutex_unlock(&clients_mutex);
}

void remove_user(int client_socket)
{
    pthread_mutex_lock(&clients_mutex);

    Client *current = clients;
    Client *previous = NULL;

    while (current != NULL)
    {
        if (current->client_socket == client_socket)
        {
            if (previous == NULL)
            {
                clients = current->next;
            }
            else
            {
                previous->next = current->next;
            }
            free(current);
            pthread_mutex_unlock(&clients_mutex);
            return;
        }
        previous = current;
        current = current->next;
    }

    pthread_mutex_unlock(&clients_mutex);
}

int count_connected_users()
{
    pthread_mutex_lock(&clients_mutex);

    int count = 0;
    Client *current = clients;

    while (current != NULL)
    {
        count++;
        current = current->next;
    }

    pthread_mutex_unlock(&clients_mutex);
    return count;
}

int create_server_socket()
{
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    if (listen(server_socket, MAX_USERS_CONNECTED) < 0)
    {
        perror("Listen failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d\n", PORT);

    return server_socket;
}

// Função para aceitar conexão de um cliente
int accept_client_connection(int server_socket)
{
    int client_socket = accept(server_socket, NULL, NULL);

    if (client_socket < 0)
    {
        perror("Accept failed");
        close(server_socket);
        exit(EXIT_FAILURE);
    }

    return client_socket;
}

// Função para conectar usuário ao servidor
void connect_user(int client_socket)
{
    add_user(client_socket);

    char welcome_message[MAX_MESSAGE_SIZE];
    snprintf(welcome_message, sizeof(welcome_message), "Welcome! Type the expression to evaluate or 'quit' to disconnect.\n");
    send(client_socket, welcome_message, strlen(welcome_message), 0);
}

void disconnect_user(int client_socket)
{
    remove_user(client_socket);
    close(client_socket);
}

void process_client_command(int client_socket, const char *message)
{
    if (client_socket < 0)
        return;

    double num1 = 0;
    double num2 = 0;
    char *rest = (char *)malloc(MAX_MESSAGE_SIZE * sizeof(char));
    int match_count = sscanf(message, "%*s %lf %lf %s", &num1, &num2, rest);

    if (match_count != 2 && strncmp(message, "QUIT", 4) != 0)
    {
        const char *error_msg = "ERR EINV Invalid command format. Use: OPERATION NUMBER1 NUMBER2\n";
        send(client_socket, error_msg, strlen(error_msg), 0);
        return;
    }

    char response[MAX_MESSAGE_SIZE];
    double result = 0;

    if (strncmp(message, "ADD", 3) == 0)
    {
        result = num1 + num2;
    }
    else if (strncmp(message, "SUB", 3) == 0)
    {
        result = num1 - num2;
    }
    else if (strncmp(message, "MUL", 3) == 0)
    {
        result = num1 * num2;
    }
    else if (strncmp(message, "DIV", 3) == 0)
    {
        if (num2 == 0)
        {
            const char *error_msg = "ERR EZDV Division by zero is not allowed.\n";
            send(client_socket, error_msg, strlen(error_msg), 0);
            return;
        }

        result = num1 / num2;
    }
    else if (strncmp(message, "QUIT", 4) == 0)
    {
        const char *goodbye_msg = "Goodbye!\n";
        send(client_socket, goodbye_msg, strlen(goodbye_msg), 0);
        disconnect_user(client_socket);
        return;
    }
    else
    {
        const char *error_msg = "ERR EINV Unknown operation. Use ADD, SUB, MUL, DIV or 'quit' to disconnect.\n";
        send(client_socket, error_msg, strlen(error_msg), 0);
        return;
    }

    snprintf(response, sizeof(response), "OK %.2f\n", result);
    send(client_socket, response, strlen(response), 0);
}

typedef struct
{
    int client_socket;
} ClientData;

// Função para lidar com cada cliente em uma thread separada
void *handle_client(void *arg)
{
    ClientData *client_data = (ClientData *)arg;
    int client_socket = client_data->client_socket;
    free(client_data);

    char message[MAX_MESSAGE_SIZE];

    while (1)
    {
        memset(message, 0, sizeof(message));
        ssize_t bytes_received = recv(client_socket, message, sizeof(message) - 1, 0);

        if (bytes_received <= 0)
        {
            printf("Client %d disconnected.\n", client_socket);
            disconnect_user(client_socket);
            break;
        }

        // Remove quebra de linha
        message[strcspn(message, "\n")] = '\0';

        if (strlen(message) > 0)
        {
            process_client_command(client_socket, message);
        }
    }

    pthread_exit(NULL);
}

int main(void)
{
    int server_socket = create_server_socket();

    printf("Chat server started. Waiting for connections...\n");

    while (1)
    {
        int client_socket = accept_client_connection(server_socket);

        if (count_connected_users() >= MAX_USERS_CONNECTED)
        {
            const char *error = "ERR ESRV Server is full. Maximum number of users reached. Try again later.\n";
            send(client_socket, error, strlen(error), 0);
            close(client_socket);
            continue;
        }

        connect_user(client_socket);

        printf("Client %d connected.\n", client_socket);

        // Criar thread para lidar com o cliente
        pthread_t client_thread;
        ClientData *client_data = malloc(sizeof(ClientData));
        client_data->client_socket = client_socket;

        if (pthread_create(&client_thread, NULL, handle_client, client_data) != 0)
        {
            perror("Failed to create client thread");
            disconnect_user(client_socket);
            free(client_data);
            continue;
        }

        // Detach thread para limpeza automática
        pthread_detach(client_thread);
    }

    close(server_socket);
    return EXIT_SUCCESS;
}
