#include <stdio.h>

#define MAX 100

int main()
{
    int n, i;
    int a[MAX], b[MAX], c[MAX], d[MAX];

    char ip[MAX][20];
    char className[MAX][10];
    char noOfNW[MAX][20];
    char noOfHost[MAX][20];
    char lba[MAX][20];
    char dba[MAX][20];

    printf("Enter number of IP addresses: ");

    if (scanf("%d", &n) != 1 || n < 1 || n > MAX)
    {
        printf("Invalid number of IP addresses.\n");
        return 1;
    }

    printf("\nEnter %d IP addresses:\n\n", n);

    // Take all IP addresses first
    for (i = 0; i < n; i++)
    {
        printf("IP %d: ", i + 1);

        if (scanf("%d.%d.%d.%d",
                  &a[i], &b[i], &c[i], &d[i]) != 4)
        {
            printf("Invalid IP address format.\n");
            return 1;
        }

        if (a[i] < 0 || a[i] > 255 ||
            b[i] < 0 || b[i] > 255 ||
            c[i] < 0 || c[i] > 255 ||
            d[i] < 0 || d[i] > 255)
        {
            printf("Invalid IP address.\n");
            return 1;
        }

        snprintf(ip[i], sizeof(ip[i]), "%d.%d.%d.%d",
                 a[i], b[i], c[i], d[i]);
    }

    // Process all IP addresses
    for (i = 0; i < n; i++)
    {
        // Limited Broadcast Address
        snprintf(lba[i], sizeof(lba[i]), "255.255.255.255");

        // Class A
        if (a[i] >= 1 && a[i] <= 126)
        {
            snprintf(className[i], sizeof(className[i]), "A");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "126");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "16777214");

            snprintf(dba[i], sizeof(dba[i]),
                     "%d.255.255.255", a[i]);
        }

        // Class B
        else if (a[i] >= 128 && a[i] <= 191)
        {
            snprintf(className[i], sizeof(className[i]), "B");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "16384");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "65534");

            snprintf(dba[i], sizeof(dba[i]),
                     "%d.%d.255.255", a[i], b[i]);
        }

        // Class C
        else if (a[i] >= 192 && a[i] <= 223)
        {
            snprintf(className[i], sizeof(className[i]), "C");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "2097152");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "254");

            snprintf(dba[i], sizeof(dba[i]),
                     "%d.%d.%d.255", a[i], b[i], c[i]);
        }

        // Class D
        else if (a[i] >= 224 && a[i] <= 239)
        {
            snprintf(className[i], sizeof(className[i]), "D");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "N/A");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "N/A");
            snprintf(dba[i], sizeof(dba[i]), "N/A");
        }

        // Class E
        else if (a[i] >= 240 && a[i] <= 255)
        {
            snprintf(className[i], sizeof(className[i]), "E");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "N/A");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "N/A");
            snprintf(dba[i], sizeof(dba[i]), "N/A");
        }

        // Reserved first octets: 0 and 127
        else
        {
            snprintf(className[i], sizeof(className[i]), "Special");
            snprintf(noOfNW[i], sizeof(noOfNW[i]), "-");
            snprintf(noOfHost[i], sizeof(noOfHost[i]), "-");
            snprintf(lba[i], sizeof(lba[i]), "-");
            snprintf(dba[i], sizeof(dba[i]), "-");
        }
    }

    // Print the complete table after all inputs
    printf("\n");
    printf("+-----------------+---------+---------------+---------------+-----------------+-----------------+\n");
    printf("| IP Address      | Class   | No. of NW     | No. of Host   | LBA             | DBA             |\n");
    printf("+-----------------+---------+---------------+---------------+-----------------+-----------------+\n");

    for (i = 0; i < n; i++)
    {
        printf("| %-15s | %-7s | %-13s | %-13s | %-15s | %-15s |\n",
               ip[i], className[i], noOfNW[i], noOfHost[i],
               lba[i], dba[i]);

        printf("+-----------------+---------+---------------+---------------+-----------------+-----------------+\n");
    }

    return 0;
}