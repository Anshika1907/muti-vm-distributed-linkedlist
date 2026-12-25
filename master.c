#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define MASTER_PORT 8080
#define SERVER_PORT 8081
#define S1_IP "192.168.56.103"
#define S2_IP "192.168.56.104"

int global_seq = 1;

typedef struct Item {
    int seq;
    int val;
    int server;
} Item;

void send_to_server(const char* ip, const char* msg, char* reply) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, ip, &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        strcpy(reply, "ERR_CONNECT");
        close(sock);
        return;
    }
    send(sock, msg, strlen(msg), 0);
    memset(reply, 0, 2048);
    read(sock, reply, 2047);
    close(sock);
}

int parse_items(char* raw, int srv_id, Item* arr, int start_idx) {
    if (strcmp(raw, "EMPTY") == 0 || strncmp(raw, "ERR", 3) == 0) return start_idx;
    char* token = strtok(raw, ",");
    while (token) {
        int s, v;
        if (sscanf(token, "%d:%d", &s, &v) == 2) {
            arr[start_idx].seq = s;
            arr[start_idx].val = v;
            arr[start_idx].server = srv_id;
            start_idx++;
        }
        token = strtok(NULL, ",");
    }
    return start_idx;
}

int cmp_items(const void* a, const void* b) {
    return ((Item*)a)->seq - ((Item*)b)->seq;
}

int main() {
    int server_fd, client_sock;
    struct sockaddr_in address;
    int opt = 1, addrlen = sizeof(address);
    char buffer[2048], response[2048], s_reply[2048];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(MASTER_PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 5);
    printf("Master Node listening on port %d...\n", MASTER_PORT);

    while (1) {
        client_sock = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        memset(buffer, 0, sizeof(buffer));
        read(client_sock, buffer, sizeof(buffer) - 1);

        int val, target;
        char cmd[128];

        if (sscanf(buffer, "INSERT %d", &val) == 1) {
            int seq = global_seq++;
            const char* target_ip = (val % 2 == 0) ? S1_IP : S2_IP;
            int srv_num = (val % 2 == 0) ? 1 : 2;
            sprintf(cmd, "INSERT %d %d", seq, val);
            send_to_server(target_ip, cmd, s_reply);
            sprintf(response, "Inserted %d (seq=%d) into Server-%d [%s]", val, seq, srv_num, s_reply);
        } else if (strncmp(buffer, "VIEW1", 5) == 0) {
            send_to_server(S1_IP, "GET", s_reply);
            sprintf(response, "Server-1 (Even): %s", s_reply);
        } else if (strncmp(buffer, "VIEW2", 5) == 0) {
            send_to_server(S2_IP, "GET", s_reply);
            sprintf(response, "Server-2 (Odd): %s", s_reply);
        } else if (strncmp(buffer, "VIEWALL", 7) == 0) {
            char r1[2048], r2[2048];
            Item items[256];
            send_to_server(S1_IP, "GET", r1);
            send_to_server(S2_IP, "GET", r2);

            int count = parse_items(r1, 1, items, 0);
            count = parse_items(r2, 2, items, count);
            qsort(items, count, sizeof(Item), cmp_items);

            if (count == 0) {
                strcpy(response, "Distributed List is EMPTY");
            } else {
                strcpy(response, "Merged List (Order of Arrival):\n");
                for (int i = 0; i < count; i++) {
                    char line[64];
                    sprintf(line, "  [seq %d] %d (Server-%d) ->\n", items[i].seq, items[i].val, items[i].server);
                    strcat(response, line);
                }
                strcat(response, "  NULL");
            }
        } else if (sscanf(buffer, "MIGRATE %d %d", &val, &target) == 2) {
            const char* src_ip = (target == 2) ? S1_IP : S2_IP;
            const char* dst_ip = (target == 2) ? S2_IP : S1_IP;
            sprintf(cmd, "DELETE %d", val);
            send_to_server(src_ip, cmd, s_reply);

            int found_seq;
            if (sscanf(s_reply, "DELETED %d", &found_seq) == 1) {
                sprintf(cmd, "INSERT %d %d", found_seq, val);
                send_to_server(dst_ip, cmd, s_reply);
                sprintf(response, "Migrated %d (seq=%d) to Server-%d", val, found_seq, target);
            } else {
                sprintf(response, "Value %d not found on source server", val);
            }
        } else {
            strcpy(response, "Unknown command");
        }

        send(client_sock, response, strlen(response), 0);
        close(client_sock);
    }
    return 0;
}