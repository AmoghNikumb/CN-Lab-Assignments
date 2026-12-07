
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

struct Packet
{
    int frame;
    int event;
    float senderTime;
    float receiverTime;
};

int main()
{
    int sock, ack;
    struct Packet packet;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    // Create UDP socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    // Configure receiver address
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(sock, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    printf("--- RECEIVER SIDE ---\n");
    printf("Receiver waiting for frames...\n");

    while (1)
    {
        int result = recvfrom(sock, &packet, sizeof(packet), 0,
                              (struct sockaddr *)&client, &len);

        if (result != sizeof(packet))
            continue;

        packet.frame = ntohl(packet.frame);
        packet.event = ntohl(packet.event);

        // Check end of transmission
        if (packet.frame == -1)
        {
            printf("\nTotal Receiver Time: %.2f\n",
                   packet.receiverTime);

            printf("All frames received successfully.\n");
            break;
        }

        printf("\nReceiver Window: [%d]\n", packet.frame);

        printf("At T%d: Frame %d received successfully.\n",
               packet.event + 1, packet.frame);

        ack = htonl(packet.frame);

        printf("At T%d: ACK %d sent.\n",
               packet.event + 2, packet.frame);

        // Send ACK to sender
        sendto(sock, &ack, sizeof(ack), 0,
               (struct sockaddr *)&client, len);
    }

    close(sock);
    return 0;
}
