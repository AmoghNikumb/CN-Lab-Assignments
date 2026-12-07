
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9000
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 4096
#define SOURCE_DIR "source_files"

int sendAll(int sock, const void *data, size_t size)
{
    size_t sent = 0;
    const char *ptr = (const char *)data;

    while (sent < size)
    {
        ssize_t n = send(sock, ptr + sent, size - sent, 0);

        if (n <= 0)
            return 0;

        sent += n;
    }

    return 1;
}

uint64_t hostToNetwork64(uint64_t value)
{
    uint32_t high = htonl((uint32_t)(value >> 32));
    uint32_t low = htonl((uint32_t)value);

    return ((uint64_t)low << 32) | high;
}

int hasExtension(const char *name, const char *extension)
{
    size_t nameLen = strlen(name);
    size_t extLen = strlen(extension);

    if (nameLen < extLen)
        return 0;

    return strcmp(name + nameLen - extLen, extension) == 0;
}

int supportedFile(const char *name)
{
    return hasExtension(name, ".txt") ||
           hasExtension(name, ".mp3") ||
           hasExtension(name, ".mp4");
}

int sendFile(int sock, const char *filename)
{
    char path[512];
    char buffer[BUFFER_SIZE];

    snprintf(path, sizeof(path), "%s/%s",
             SOURCE_DIR, filename);

    FILE *fp = fopen(path, "rb");

    if (fp == NULL)
    {
        perror("Cannot open file");
        return 0;
    }

    if (fseek(fp, 0, SEEK_END) != 0)
    {
        fclose(fp);
        return 0;
    }

    long length = ftell(fp);

    if (length < 0 || fseek(fp, 0, SEEK_SET) != 0)
    {
        fclose(fp);
        return 0;
    }

    size_t nameLength = strlen(filename);

    if (nameLength == 0 || nameLength > 255)
    {
        printf("Invalid filename.\n");
        fclose(fp);
        return 0;
    }

    uint16_t netNameLength = htons((uint16_t)nameLength);
    uint64_t netFileSize = hostToNetwork64((uint64_t)length);

    // Send filename length, file size and filename
    if (!sendAll(sock, &netNameLength, sizeof(netNameLength)) ||
        !sendAll(sock, &netFileSize, sizeof(netFileSize)) ||
        !sendAll(sock, filename, nameLength))
    {
        printf("Failed to send file information.\n");
        fclose(fp);
        return 0;
    }

    // Send file contents in chunks
    size_t bytesRead;

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fp)) > 0)
    {
        if (!sendAll(sock, buffer, bytesRead))
        {
            printf("File transfer failed.\n");
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp))
    {
        printf("Error reading file.\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);

    printf("Sent: %s (%ld bytes)\n", filename, length);

    return 1;
}

int main(void)
{
    int sock;
    struct sockaddr_in serverAddress;

    int choice;
    char filename[256];
    char fullPath[512];
    char extension[5] = "";

    int success = 1;

    mkdir(SOURCE_DIR, 0777);

    printf("1. Send a TXT file\n");
    printf("2. Send an MP3 file\n");
    printf("3. Send an MP4 file\n");
    printf("4. Send ALL supported files\n");

    printf("Enter your choice: ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid choice.\n");
        return 1;
    }

    // Clear input buffer
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);

    switch (choice)
    {
        case 1:
            strcpy(extension, ".txt");
            break;

        case 2:
            strcpy(extension, ".mp3");
            break;

        case 3:
            strcpy(extension, ".mp4");
            break;

        case 4:
            break;

        default:
            printf("Invalid choice.\n");
            return 1;
    }

    // Validate selected filename before connecting
    if (choice >= 1 && choice <= 3)
    {
        printf("Files must be inside '%s'.\n", SOURCE_DIR);

        printf("Enter filename (including extension): ");

        if (fgets(filename, sizeof(filename), stdin) == NULL)
        {
            printf("Invalid input.\n");
            return 1;
        }

        // Remove trailing newline
        filename[strcspn(filename, "\n")] = '\0';

        if (strchr(filename, '/') != NULL ||
            strchr(filename, '\\') != NULL ||
            !supportedFile(filename) ||
            !hasExtension(filename, extension))
        {
            printf("Invalid filename or file type.\n");
            return 1;
        }

        snprintf(fullPath, sizeof(fullPath), "%s/%s",
                 SOURCE_DIR, filename);

        struct stat fileInfo;

        if (stat(fullPath, &fileInfo) != 0 ||
            !S_ISREG(fileInfo.st_mode))
        {
            printf("File not found: %s\n", fullPath);
            return 1;
        }
    }

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP,
                  &serverAddress.sin_addr) != 1)
    {
        printf("Invalid server IP address.\n");
        close(sock);
        return 1;
    }

    // Connect to receiver
    if (connect(sock, (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed. Start the receiver first");
        close(sock);
        return 1;
    }

    printf("Connected to receiver.\n");

    // Send single selected file
    if (choice >= 1 && choice <= 3)
    {
        success = sendFile(sock, filename);
    }

    // Send all supported files
    else if (choice == 4)
    {
        DIR *dir = opendir(SOURCE_DIR);

        if (dir == NULL)
        {
            perror("Cannot open source folder");
            close(sock);
            return 1;
        }

        struct dirent *entry;
        int count = 0;

        while ((entry = readdir(dir)) != NULL)
        {
            if (!supportedFile(entry->d_name))
                continue;

            snprintf(fullPath, sizeof(fullPath),
                     "%s/%s", SOURCE_DIR, entry->d_name);

            struct stat fileInfo;

            if (stat(fullPath, &fileInfo) != 0 ||
                !S_ISREG(fileInfo.st_mode))
                continue;

            if (!sendFile(sock, entry->d_name))
            {
                success = 0;
                break;
            }

            count++;
        }

        closedir(dir);

        printf("Total files sent: %d\n", count);
    }

    // Send end-of-transfer marker
    if (success)
    {
        uint16_t endMarker = 0;

        success = sendAll(sock, &endMarker,
                          sizeof(endMarker));
    }

    if (success)
        printf("Transfer completed successfully.\n");
    else
        printf("Transfer did not complete successfully.\n");

    close(sock);

    return success ? 0 : 1;
}
