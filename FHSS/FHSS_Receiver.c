
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_LEN 100
#define MAX_WORDS 100

int main() {
    int port[] = {9000, 9001, 9002, 9003, 9004};
    int hop[] = {3, 1, 0, 4, 2};

    int receiverSocket[5];
    struct sockaddr_in receiverAddress[5];
    struct sockaddr_in transmitterAddress;

    char words[MAX_WORDS][MAX_LEN];
    char buffer[MAX_LEN];

    int totalReceived = 0;
    int currentHop = 0;

    socklen_t len = sizeof(transmitterAddress);

    // Create five UDP sockets
    for (int i = 0; i < 5; i++) {
        receiverSocket[i] = socket(AF_INET, SOCK_DGRAM, 0);

        if (receiverSocket[i] < 0) {
            perror("Socket creation failed");
            return 1;
        }

        memset(&receiverAddress[i], 0, sizeof(receiverAddress[i]));

        receiverAddress[i].sin_family = AF_INET;
        receiverAddress[i].sin_port = htons(port[i]);
        receiverAddress[i].sin_addr.s_addr = INADDR_ANY;

        if (bind(receiverSocket[i],
                 (struct sockaddr *)&receiverAddress[i],
                 sizeof(receiverAddress[i])) < 0) {
            perror("Bind failed");
            return 1;
        }
    }

    printf("FHSS Receiver Started\n");
    printf("Listening on ports: 9000 9001 9002 9003 9004\n\n");

    printf("Waiting for incoming words...\n\n");

    // Receive words according to hopping sequence
    while (totalReceived < MAX_WORDS) {

        int expectedHop = hop[currentHop];

        int bytes = recvfrom(receiverSocket[expectedHop],
                             buffer,
                             MAX_LEN - 1,
                             0,
                             (struct sockaddr *)&transmitterAddress,
                             &len);

        if (bytes < 0) {
            perror("Receive failed");
            break;
        }

        buffer[bytes] = '\0';

        strcpy(words[totalReceived], buffer);

        printf("Hop %d | Port %d | Received word: %s\n",
               expectedHop, port[expectedHop], buffer);

        totalReceived++;
        currentHop = (currentHop + 1) % 5;
    }

    printf("\nMessage received successfully.\n");
    printf("Received Message: ");

    for (int i = 0; i < totalReceived; i++) {
        printf("%s ", words[i]);
    }

    printf("\n");

    for (int i = 0; i < 5; i++)
        close(receiverSocket[i]);

    return 0;
}
