#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9000
#define BUFFER_SIZE 4096
#define SAVE_DIR "received_files"

int receiveAll(int sock, void *data, size_t size)
{
    size_t received = 0;
    char *ptr = (char *)data;

    while (received < size)
    {
        ssize_t n = recv(sock, ptr + received,
                         size - received, 0);

        if (n <= 0)
            return 0;

        received += n;
    }

    return 1;
}

uint64_t networkToHost64(uint64_t value)
{
    uint32_t high = ntohl((uint32_t)(value >> 32));
    uint32_t low = ntohl((uint32_t)value);

    return ((uint64_t)low << 32) | high;
}

int main(void)
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress;
    uint16_t nameLength;
    uint64_t fileSize;
    char filename[256];
    char path[512];
    char buffer[BUFFER_SIZE];

    mkdir(SAVE_DIR, 0777);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        return 1;
    }

    printf("Receiver is waiting on port %d...\n", PORT);

    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket < 0)
    {
        perror("Accept failed");
        close(serverSocket);
        return 1;
    }

    printf("Transmitter connected!\n");

    while (1)
    {
        if (!receiveAll(clientSocket, &nameLength,
                        sizeof(nameLength)))
            break;

        nameLength = ntohs(nameLength);

        // A zero-length filename signals the end
        if (nameLength == 0)
        {
            printf("All transfers completed.\n");
            break;
        }

        if (nameLength >= sizeof(filename))
        {
            printf("Invalid filename length.\n");
            break;
        }

        if (!receiveAll(clientSocket, &fileSize,
                        sizeof(fileSize)))
            break;

        fileSize = networkToHost64(fileSize);

        if (!receiveAll(clientSocket, filename, nameLength))
            break;

        filename[nameLength] = '\0';

        // Reject unsafe filenames
        if (strchr(filename, '/') != NULL ||
            strchr(filename, '\\') != NULL ||
            strcmp(filename, ".") == 0 ||
            strcmp(filename, "..") == 0)
        {
            printf("Unsafe filename received.\n");
            break;
        }

        snprintf(path, sizeof(path), "%s/%s",
                 SAVE_DIR, filename);

        FILE *fp = fopen(path, "wb");

        if (fp == NULL)
        {
            perror("Cannot create destination file");
            break;
        }

        uint64_t remaining = fileSize;
        int failed = 0;

        while (remaining > 0)
        {
            size_t chunk = remaining > BUFFER_SIZE
                         ? BUFFER_SIZE : (size_t)remaining;

            if (!receiveAll(clientSocket, buffer, chunk))
            {
                failed = 1;
                break;
            }

            if (fwrite(buffer, 1, chunk, fp) != chunk)
            {
                failed = 1;
                break;
            }

            remaining -= chunk;
        }

        fclose(fp);

        if (failed)
        {
            remove(path);
            printf("Transfer failed for %s.\n", filename);
            break;
        }

        printf("Received: %s (%llu bytes)\n",
               filename, (unsigned long long)fileSize);
    }

    close(clientSocket);
    close(serverSocket);

    return 0;
}
