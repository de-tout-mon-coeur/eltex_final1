#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 5001
#define MAX_CLIENTS 128
#define CLOSE_MSG "CLOSE"

struct client {
    uint32_t ip;
    uint16_t port;
    int counter;
};

struct client clients[MAX_CLIENTS];
int client_count = 0;

int find_client(uint32_t ip, uint16_t port)
{
    for (int i = 0; i < client_count; i++)
    {
        if (clients[i].ip == ip && clients[i].port == port)
            return i;
    }
    return -1;
}

void remove_client(int idx)
{
    for (int i = idx; i < client_count-1; i++)
    {
        clients[i] = clients[i+1];
    }
    client_count--;
}

int main()
{
    int sockfd;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len = sizeof(cliaddr);
    char buf[1024];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("socket");
        exit(1);
    }

    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0)
    {
        perror("bind");
        exit(1);
    }

    while (1)
    {
        memset(buf, 0, sizeof(buf));
        ssize_t n = recvfrom(sockfd, buf, sizeof(buf) - 1, 0, (struct sockaddr*)&cliaddr, &len);
        printf("Server got: %s\n", buf);
        if (n <= 0)
            continue;

        buf[n] = '\0';

        uint32_t ip = cliaddr.sin_addr.s_addr;
        uint16_t port = cliaddr.sin_port;

        int idx = find_client(ip, port);

        if (strcmp(buf, CLOSE_MSG) == 0)
        {
            if (idx >= 0)
            {
                printf("Client left.\n");
                remove_client(idx);
            }
            continue;
        }

        if (idx < 0)
        {
            idx = client_count++;
            clients[idx].ip = ip;
            clients[idx].port = port;
            clients[idx].counter = 0;
        }

        clients[idx].counter++;

        char reply[1024];
        snprintf(reply, sizeof(reply), "%s %d", buf, clients[idx].counter);

        sendto(sockfd, reply, strlen(reply) + 1, 0, (struct sockaddr*)&cliaddr, len);
    }
}