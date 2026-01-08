#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 5001
#define CLIENT_PORT 12345
#define CLOSE_MSG "CLOSE"

int sock;
struct sockaddr_in servaddr;

struct UdpHeader {
    u_short src_port;
    u_short targ_port;
    u_short length;
    u_short checksum;
};

void send_message(const char *msg)
{
    char buf[1024];
    struct UdpHeader header;

    header.src_port = htons(CLIENT_PORT);
    header.targ_port = htons(SERVER_PORT);
    header.length = htons(sizeof(struct UdpHeader) + strlen(msg));
    header.checksum = 0;

    memcpy(buf, &header, sizeof(header));
    memcpy(buf + sizeof(header), msg, strlen(msg));

    sendto(sock, buf, sizeof(header) + strlen(msg), 0, (struct sockaddr*)&servaddr, sizeof(servaddr));
}

void handle_exit(int sig)
{
    send_message(CLOSE_MSG);
    close(sock);
    printf("\nClient left.\n");
    exit(0);
}

int main()
{
    signal(SIGINT, handle_exit);
    signal(SIGTERM, handle_exit);

    sock = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);
    if (sock < 0) 
    { 
        perror("socket"); 
        exit(1); 
    }

    servaddr.sin_family = AF_INET;
    inet_pton(AF_INET, SERVER_IP, &servaddr.sin_addr);
    servaddr.sin_port = htons(SERVER_PORT);

    char message[512];
    char rcvbuf[1024];
    socklen_t len = sizeof(servaddr);

    while (1)
    {
        if (!fgets(message, sizeof(message), stdin)) 
            break;
        message[strcspn(message, "\n")] = 0;
        if (strlen(message) == 0) 
            continue;

        send_message(message);

        while (1)
        {
            ssize_t received = recvfrom(sock, rcvbuf, sizeof(rcvbuf), 0, NULL, NULL);
            if (received > sizeof(struct iphdr) + sizeof(struct UdpHeader))
            {
                struct iphdr *iph = (struct iphdr *)rcvbuf;
                struct UdpHeader *udp_hdr = (struct UdpHeader *)(rcvbuf + iph->ihl*4);

                if (ntohs(udp_hdr->targ_port) == CLIENT_PORT)
                {
                    printf("Client got: %.*s\n", (int)(ntohs(udp_hdr->length) - sizeof(struct UdpHeader)), (char*)(udp_hdr + 1));
                    break;
                }
            }
        }
    }

    handle_exit(0);
    return 0;
}