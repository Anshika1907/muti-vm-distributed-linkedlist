#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8081

typedef struct Node {
    int seq_id;
    int val;
    struct Node* next;
} Node;

Node* head = NULL;

void insert_node(int seq_id, int val) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    new_node->seq_id = seq_id;
    new_node->val = val;
    new_node->next = NULL;

    if (!head) {
        head = new_node;
        return;
    }
    Node* temp = head;
    while (temp->next) temp = temp->next;
    temp->next = new_node;
}

int delete_node(int val, int* out_seq) {
    Node *temp = head, *prev = NULL;
    while (temp) {
        if (temp->val == val) {
            *out_seq = temp->seq_id;
            if (prev) prev->next = temp->next;
            else head = temp->next;
            free(temp);
            return 1;
        }
        prev = temp;
        temp = temp->next;
    }
    return 0;
}

void serialize_list(char* buf) {
    buf[0] = '\0';
    Node* temp = head;
    char entry[64];
    while (temp) {
        sprintf(entry, "%d:%d,", temp->seq_id, temp->val);
        strcat(buf, entry);
        temp = temp->next;
    }
    if (strlen(buf) == 0) strcpy(buf, "EMPTY");
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1, addrlen = sizeof(address);
    char buffer[2048] = {0}, response[2048] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 5);
    printf("Storage Server listening on port %d...\n", PORT);

    while (1) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        memset(buffer, 0, sizeof(buffer));
        read(new_socket, buffer, sizeof(buffer) - 1);

        int seq, val;
        if (sscanf(buffer, "INSERT %d %d", &seq, &val) == 2) {
            insert_node(seq, val);
            printf("Inserted [seq=%d, val=%d]\n", seq, val);
            strcpy(response, "OK");
        } else if (strncmp(buffer, "GET", 3) == 0) {
            serialize_list(response);
        } else if (sscanf(buffer, "DELETE %d", &val) == 1) {
            int found_seq = -1;
            if (delete_node(val, &found_seq)) {
                sprintf(response, "DELETED %d", found_seq);
                printf("Deleted val=%d (seq=%d)\n", val, found_seq);
            } else {
                strcpy(response, "NOT_FOUND");
            }
        }
        send(new_socket, response, strlen(response), 0);
        close(new_socket);
    }
    return 0;
}