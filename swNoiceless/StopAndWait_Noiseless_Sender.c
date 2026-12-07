
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

struct Packet
{
    int frame;
    int event;
    float senderTime;
    float receiverTime;
};

int main()
{
    int sock, n, mode, lostFrame;
    int ack, attempt, event = 1;
    float Tt, Tp, timeout, totalTime;

    struct Packet packet;
    struct sockaddr_in receiver;
    socklen_t len = sizeof(receiver);

    struct timeval tv;

    // Create UDP socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    // Receiver address
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(8080);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("1. Stop and Wait\n");
    printf("2. Stop and Wait ARQ\n");

    printf("Enter mode: ");
    scanf("%d", &mode);

    printf("Enter number of frames: ");
    scanf("%d", &n);

    printf("Enter transmission time (Tt): ");
    scanf("%f", &Tt);

    printf("Enter propagation time (Tp): ");
    scanf("%f", &Tp);

    if (mode == 2)
    {
        printf("Enter frame number to lose (0 for no loss): ");
        scanf("%d", &lostFrame);
    }
    else
    {
        lostFrame = 0;
    }

    // Validate inputs
    if ((mode != 1 && mode != 2) ||
        n <= 0 || n > 100 ||
        Tt <= 0 || Tp < 0 ||
        lostFrame < 0 || lostFrame > n)
    {
        printf("Invalid input!\n");
        close(sock);
        return 1;
    }

    // Calculate timeout
    timeout = 2 * Tt + 2 * Tp;

    tv.tv_sec = (int)timeout;
    tv.tv_usec = (int)((timeout - tv.tv_sec) * 1000000);

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &tv, sizeof(tv));

    printf("\n--- SENDER SIDE ---\n");

    for (int i = 1; i <= n; i++)
    {
        attempt = 0;

        printf("\nSender Window: [%d]\n", i);

        while (1)
        {
            attempt++;

            int sendEvent = event;

            if (attempt == 1)
                printf("\nAt T%d: Frame %d sent.\n",
                       sendEvent, i);
            else
                printf("\nAt T%d: Retransmitting Frame %d.\n",
                       sendEvent, i);

            // Prepare packet
            packet.frame = htonl(i);
            packet.event = htonl(sendEvent);
            packet.senderTime = 0;
            packet.receiverTime = 0;

            // Simulate loss of first transmission
            if (mode == 2 && i == lostFrame && attempt == 1)
            {
                printf("Frame %d is LOST!\n", i);
            }
            else
            {
                sendto(sock, &packet, sizeof(packet), 0,
                       (struct sockaddr *)&receiver, len);
            }

            printf("Timer started for Frame %d.\n", i);

            // Wait for ACK
            int result = recvfrom(sock, &ack, sizeof(ack),
                                  0, NULL, NULL);

            if (result == sizeof(ack))
            {
                ack = ntohl(ack);

                if (ack == i)
                {
                    printf("At T%d: ACK %d received.\n",
                           sendEvent + 3, ack);

                    printf("Timer stopped for Frame %d.\n", i);

                    event = sendEvent + 4;
                    break;
                }
            }

            // Timeout occurred
            printf("At T%d: Timeout occurred.\n",
                   sendEvent + 1);

            event = sendEvent + 2;
        }
    }

    // Calculate total transmission time
    totalTime = n * (Tt + 2 * Tp);

    if (mode == 2 && lostFrame != 0)
        totalTime += timeout;

    // Send completion message
    packet.frame = htonl(-1);
    packet.event = htonl(event);
    packet.senderTime = totalTime;
    packet.receiverTime = totalTime - Tp;

    sendto(sock, &packet, sizeof(packet), 0,
           (struct sockaddr *)&receiver, len);

    printf("\nTotal Sender Time: %.2f\n", totalTime);
    printf("All frames transmitted successfully.\n");

    close(sock);
    return 0;
}
