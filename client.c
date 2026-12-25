#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define MASTER_IP "192.168.56.101"
#define MASTER_PORT 8080

void send_request(const char* req) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr;
    char reply[2048] = {0};

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(MASTER_PORT);
    inet_pton(AF_INET, MASTER_IP, &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("Error: Could not connect to Master (%s:%d)\n", MASTER_IP, MASTER_PORT);
        close(sock);
        return;
    }

    send(sock, req, strlen(req), 0);
    read(sock, reply, sizeof(reply) - 1);
    printf("\n%s\n", reply);
    close(sock);
}

int main() {
    int choice, val, target;
    char req[128];

    while (1) {
        printf("\n=== Distributed Linked List Client ===\n");
        printf("1. Insert Number\n");
        printf("2. View Server-1 (Even)\n");
        printf("3. View Server-2 (Odd)\n");
        printf("4. View Full Distributed List\n");
        printf("5. Migrate Node (1 or 2)\n");
        printf("6. Exit\n");
        printf("Choice: ");
        scanf("%d", &choice);

        if (choice == 1) {
            printf("Enter integer: ");
            scanf("%d", &val);
            sprintf(req, "INSERT %d", val);
            send_request(req);
        } else if (choice == 2) {
            send_request("VIEW1");
        } else if (choice == 3) {
            send_request("VIEW2");
        } else if (choice == 4) {
            send_request("VIEWALL");
        } else if (choice == 5) {
            printf("Enter value to migrate: ");
            scanf("%d", &val);
            printf("Destination server (1 or 2): ");
            scanf("%d", &target);
            sprintf(req, "MIGRATE %d %d", val, target);
            send_request(req);
        } else if (choice == 6) {
            break;
        }
    }
    return 0;
}