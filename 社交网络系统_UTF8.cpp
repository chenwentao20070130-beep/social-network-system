#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_USERS 1000
#define MAX_NAME_LEN 64

/* 用户 ID 从 1 开始，因此有效 ID 范围是 1～MAX_USERS-1。 */
typedef struct User {
    int id;
    char name[MAX_NAME_LEN];
    bool exists;
} User;

typedef struct AdjListNode {
    int userId;
    struct AdjListNode *next;
} AdjListNode;

typedef struct AdjList {
    AdjListNode *head;
} AdjList;

typedef struct Graph {
    User users[MAX_USERS];
    AdjList adjLists[MAX_USERS];
    int userCount;
    int nextId;
} Graph;

/* ---------- 基础工具 ---------- */

static bool isValidUser(const Graph *graph, int userId) {
    return graph != NULL &&
           userId > 0 &&
           userId < MAX_USERS &&
           graph->users[userId].exists;
}

/* 安全读取一行，并清理过长输入留下的字符。 */
static bool readLine(char *buffer, size_t size) {
    if (buffer == NULL || size == 0) {
        return false;
    }

    if (fgets(buffer, (int)size, stdin) == NULL) {
        return false;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* 丢弃超出缓冲区的部分 */
        }
    }

    /* 兼容 Windows 文本中的 \r\n。 */
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }

    return true;
}

static bool readInt(const char *prompt, int *value) {
    char line[128];

    while (1) {
        char *end = NULL;
        long parsed;

        printf("%s", prompt);
        if (!readLine(line, sizeof(line))) {
            return false;
        }

        parsed = strtol(line, &end, 10);

        if (end == line) {
            printf("输入无效，请输入整数！\n");
            continue;
        }

        while (*end != '\0' && isspace((unsigned char)*end)) {
            ++end;
        }

        if (*end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
            printf("输入无效，请输入有效整数！\n");
            continue;
        }

        *value = (int)parsed;
        return true;
    }
}

/* ---------- 图的初始化与内存管理 ---------- */

Graph *initGraph(void) {
    Graph *graph = (Graph *)malloc(sizeof(Graph));
    if (graph == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    graph->userCount = 0;
    graph->nextId = 1;

    for (int i = 0; i < MAX_USERS; ++i) {
        graph->users[i].id = 0;
        graph->users[i].name[0] = '\0';
        graph->users[i].exists = false;
        graph->adjLists[i].head = NULL;
    }

    return graph;
}

static AdjListNode *createAdjListNode(int userId) {
    AdjListNode *node = (AdjListNode *)malloc(sizeof(AdjListNode));
    if (node == NULL) {
        printf("邻接表节点内存分配失败！\n");
        return NULL;
    }

    node->userId = userId;
    node->next = NULL;
    return node;
}

static void freeGraph(Graph *graph) {
    if (graph == NULL) {
        return;
    }

    for (int i = 0; i < MAX_USERS; ++i) {
        AdjListNode *current = graph->adjLists[i].head;
        while (current != NULL) {
            AdjListNode *next = current->next;
            free(current);
            current = next;
        }
        graph->adjLists[i].head = NULL;
    }

    free(graph);
}

/* ---------- 用户管理 ---------- */

int addUser(Graph *graph, const char *name) {
    if (graph == NULL || name == NULL || name[0] == '\0') {
        printf("用户名称不能为空！\n");
        return -1;
    }

    /* ID 从 1 开始，数组下标 0 不使用，最多容纳 999 个用户。 */
    if (graph->userCount >= MAX_USERS - 1 || graph->nextId >= MAX_USERS) {
        printf("用户数量已达上限（最多 %d 人）！\n", MAX_USERS - 1);
        return -1;
    }

    int id = graph->nextId;
    if (id <= 0 || id >= MAX_USERS || graph->users[id].exists) {
        printf("用户 ID 分配异常，无法添加用户！\n");
        return -1;
    }

    graph->users[id].id = id;
    strncpy(graph->users[id].name, name, MAX_NAME_LEN - 1);
    graph->users[id].name[MAX_NAME_LEN - 1] = '\0';
    graph->users[id].exists = true;

    graph->nextId++;
    graph->userCount++;

    printf("用户添加成功！用户名：%s，用户 ID：%d\n",
           graph->users[id].name, id);
    return id;
}

/* ---------- 邻接表 / 好友关系管理 ---------- */

/* 判断某个邻接表中是否已经存在指定用户。 */
static bool hasFriend(const Graph *graph, int userId, int friendId) {
    if (!isValidUser(graph, userId)) {
        return false;
    }

    AdjListNode *current = graph->adjLists[userId].head;
    while (current != NULL) {
        if (current->userId == friendId) {
            return true;
        }
        current = current->next;
    }
    return false;
}

/* 添加无向边：两个用户的邻接表必须同时更新。 */
int addFriend(Graph *graph, int userId1, int userId2) {
    if (!isValidUser(graph, userId1) || !isValidUser(graph, userId2)) {
        printf("用户 ID 无效，或用户不存在！\n");
        return 0;
    }

    if (userId1 == userId2) {
        printf("不能添加自己为好友！\n");
        return 0;
    }

    if (hasFriend(graph, userId1, userId2) ||
        hasFriend(graph, userId2, userId1)) {
        printf("用户 %d 和用户 %d 已经是好友！\n", userId1, userId2);
        return 0;
    }

    AdjListNode *node1 = createAdjListNode(userId2);
    if (node1 == NULL) {
        return 0;
    }

    AdjListNode *node2 = createAdjListNode(userId1);
    if (node2 == NULL) {
        free(node1);
        return 0;
    }

    /* 两个节点都分配成功后，再同时插入，避免只建立单向关系。 */
    node1->next = graph->adjLists[userId1].head;
    node2->next = graph->adjLists[userId2].head;
    graph->adjLists[userId1].head = node1;
    graph->adjLists[userId2].head = node2;

    printf("用户 %d 和用户 %d 已成功建立好友关系！\n",
           userId1, userId2);
    return 1;
}

/* 从指定邻接表中删除某个用户；返回是否实际删除。 */
static bool removeAdjNode(Graph *graph, int userId, int targetId) {
    AdjListNode *prev = NULL;
    AdjListNode *current = graph->adjLists[userId].head;

    while (current != NULL) {
        if (current->userId == targetId) {
            if (prev == NULL) {
                graph->adjLists[userId].head = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return true;
        }

        prev = current;
        current = current->next;
    }

    return false;
}

int removeFriend(Graph *graph, int userId1, int userId2) {
    if (!isValidUser(graph, userId1) || !isValidUser(graph, userId2)) {
        printf("用户 ID 无效，或用户不存在！\n");
        return 0;
    }

    if (userId1 == userId2) {
        printf("不能删除自己与自己的好友关系！\n");
        return 0;
    }

    /* 无向图必须双向删除，避免邻接表出现不一致。 */
    bool removed1 = removeAdjNode(graph, userId1, userId2);
    bool removed2 = removeAdjNode(graph, userId2, userId1);

    if (!removed1 && !removed2) {
        printf("这两个用户目前不是好友，无需删除！\n");
        return 0;
    }

    printf("用户 %d 和用户 %d 的好友关系已删除！\n",
           userId1, userId2);
    return 1;
}

/* ---------- 好友查询 ---------- */

void getFriends(Graph *graph, int userId, int *friends, int *count) {
    if (count == NULL) {
        return;
    }

    *count = 0;
    if (!isValidUser(graph, userId) || friends == NULL) {
        return;
    }

    AdjListNode *current = graph->adjLists[userId].head;
    while (current != NULL && *count < MAX_USERS - 1) {
        if (isValidUser(graph, current->userId)) {
            friends[(*count)++] = current->userId;
        }
        current = current->next;
    }
}

/* BFS 查找最短路径，返回好友度数；不可达或用户无效时返回 -1。 */
int findShortestPath(Graph *graph, int fromUserId, int toUserId,
                     int *path, int *pathLength) {
    if (pathLength == NULL || path == NULL) {
        return -1;
    }
    *pathLength = 0;

    if (!isValidUser(graph, fromUserId) ||
        !isValidUser(graph, toUserId)) {
        return -1;
    }

    if (fromUserId == toUserId) {
        path[0] = fromUserId;
        *pathLength = 1;
        return 0;
    }

    int queue[MAX_USERS];
    int front = 0;
    int rear = 0;
    bool visited[MAX_USERS] = {false};
    int parent[MAX_USERS];
    int distance[MAX_USERS];

    for (int i = 0; i < MAX_USERS; ++i) {
        parent[i] = -1;
        distance[i] = -1;
    }

    queue[rear++] = fromUserId;
    visited[fromUserId] = true;
    distance[fromUserId] = 0;

    while (front < rear) {
        int currentId = queue[front++];

        if (currentId == toUserId) {
            int reversePath[MAX_USERS];
            int length = 0;
            int node = toUserId;

            while (node != -1 && length < MAX_USERS) {
                reversePath[length++] = node;
                node = parent[node];
            }

            *pathLength = length;
            for (int i = 0; i < length; ++i) {
                path[i] = reversePath[length - 1 - i];
            }

            return distance[toUserId];
        }

        AdjListNode *adjNode = graph->adjLists[currentId].head;
        while (adjNode != NULL) {
            int neighbor = adjNode->userId;

            if (isValidUser(graph, neighbor) && !visited[neighbor]) {
                visited[neighbor] = true;
                parent[neighbor] = currentId;
                distance[neighbor] = distance[currentId] + 1;

                if (rear < MAX_USERS) {
                    queue[rear++] = neighbor;
                }
            }

            adjNode = adjNode->next;
        }
    }

    return -1;
}

void findCommonFriends(Graph *graph, int userId1, int userId2,
                       int *commonFriends, int *count) {
    if (count == NULL) {
        return;
    }
    *count = 0;

    if (!isValidUser(graph, userId1) ||
        !isValidUser(graph, userId2) ||
        commonFriends == NULL) {
        return;
    }

    int friends1[MAX_USERS], count1 = 0;
    int friends2[MAX_USERS], count2 = 0;

    getFriends(graph, userId1, friends1, &count1);
    getFriends(graph, userId2, friends2, &count2);

    for (int i = 0; i < count1; ++i) {
        for (int j = 0; j < count2; ++j) {
            if (friends1[i] == friends2[j]) {
                commonFriends[(*count)++] = friends1[i];
                break;
            }
        }
    }
}

/* 推荐好友：好友的好友，排除自己、直接好友和重复项。 */
void recommendFriends(Graph *graph, int userId,
                      int *recommendations, int *count) {
    if (count == NULL) {
        return;
    }
    *count = 0;

    if (!isValidUser(graph, userId) || recommendations == NULL) {
        return;
    }

    bool isFriend[MAX_USERS] = {false};
    bool visited[MAX_USERS] = {false};
    int friends[MAX_USERS], friendCount = 0;

    getFriends(graph, userId, friends, &friendCount);

    for (int i = 0; i < friendCount; ++i) {
        isFriend[friends[i]] = true;
    }
    isFriend[userId] = true;

    for (int i = 0; i < friendCount; ++i) {
        int friendId = friends[i];
        AdjListNode *adjNode = graph->adjLists[friendId].head;

        while (adjNode != NULL) {
            int candidate = adjNode->userId;

            if (isValidUser(graph, candidate) &&
                !isFriend[candidate] &&
                !visited[candidate] &&
                *count < MAX_USERS - 1) {
                recommendations[(*count)++] = candidate;
                visited[candidate] = true;
            }

            adjNode = adjNode->next;
        }
    }
}

/* DFS 查找用户所在的朋友圈（连通分量）。 */
void findConnectedComponent(Graph *graph, int userId,
                            bool *visited, int *component, int *count) {
    if (!isValidUser(graph, userId) ||
        visited == NULL || component == NULL || count == NULL ||
        visited[userId] || *count >= MAX_USERS - 1) {
        return;
    }

    visited[userId] = true;
    component[(*count)++] = userId;

    AdjListNode *current = graph->adjLists[userId].head;
    while (current != NULL) {
        int neighbor = current->userId;
        if (isValidUser(graph, neighbor) && !visited[neighbor]) {
            findConnectedComponent(graph, neighbor, visited,
                                   component, count);
        }
        current = current->next;
    }
}

/* ---------- 信息显示 ---------- */

void displayAllUsers(Graph *graph) {
    if (graph == NULL || graph->userCount == 0) {
        printf("暂无用户！\n");
        return;
    }

    printf("\n========== 用户列表 ==========\n");
    printf("%-6s %-30s %-10s\n", "ID", "用户名", "好友数");
    printf("------------------------------------------------------------\n");

    for (int i = 1; i < MAX_USERS; ++i) {
        if (graph->users[i].exists) {
            int friends[MAX_USERS], count = 0;
            getFriends(graph, i, friends, &count);
            printf("%-6d %-30s %-10d\n",
                   i, graph->users[i].name, count);
        }
    }

    printf("================================\n\n");
}

void displayFriends(Graph *graph, int userId) {
    if (!isValidUser(graph, userId)) {
        printf("用户 ID 无效，或用户不存在！\n");
        return;
    }

    int friends[MAX_USERS], count = 0;
    getFriends(graph, userId, friends, &count);

    printf("\n用户 %d（%s）的好友列表：\n",
           userId, graph->users[userId].name);

    if (count == 0) {
        printf("  暂无好友\n");
    } else {
        for (int i = 0; i < count; ++i) {
            int friendId = friends[i];
            printf("  - 用户 %d：%s\n",
                   friendId, graph->users[friendId].name);
        }
    }
    printf("\n");
}

void displayPath(Graph *graph, int *path, int pathLength, int degree) {
    if (degree < 0 || pathLength <= 0) {
        printf("用户之间不可达，或用户信息无效！\n");
        return;
    }

    printf("\n最短路径（%d 度好友）：\n", degree);
    for (int i = 0; i < pathLength; ++i) {
        int userId = path[i];
        printf("用户 %d：%s", userId, graph->users[userId].name);
        if (i < pathLength - 1) {
            printf(" -> ");
        }
    }
    printf("\n\n");
}

void showMainMenu(void) {
    printf("\n========== 社交网络系统 ==========\n");
    printf("1. 添加用户\n");
    printf("2. 添加好友关系\n");
    printf("3. 删除好友关系\n");
    printf("4. 显示所有用户\n");
    printf("5. 查看好友列表\n");
    printf("6. 查找最短路径（几度好友）\n");
    printf("7. 查找共同好友\n");
    printf("8. 推荐好友\n");
    printf("9. 查找朋友圈\n");
    printf("10. 统计信息\n");
    printf("0. 退出程序\n");
    printf("==================================\n");
}

static bool inputUserInfo(char *name) {
    while (1) {
        printf("请输入用户名称：");
        if (!readLine(name, MAX_NAME_LEN)) {
            return false;
        }

        if (name[0] != '\0') {
            return true;
        }

        printf("用户名不能为空，请重新输入！\n");
    }
}

void displayStatistics(Graph *graph) {
    if (graph == NULL) {
        return;
    }

    int totalFriends = 0;
    int maxFriends = -1;
    int minFriends = MAX_USERS;
    int userWithMaxFriends = -1;

    for (int i = 1; i < MAX_USERS; ++i) {
        if (graph->users[i].exists) {
            int friends[MAX_USERS], count = 0;
            getFriends(graph, i, friends, &count);

            totalFriends += count;

            if (count > maxFriends) {
                maxFriends = count;
                userWithMaxFriends = i;
            }
            if (count < minFriends) {
                minFriends = count;
            }
        }
    }

    printf("\n========== 统计信息 ==========\n");
    printf("用户总数：%d\n", graph->userCount);
    printf("好友关系总数：%d\n", totalFriends / 2);

    if (graph->userCount > 0) {
        printf("平均好友数：%.2f\n",
               (float)totalFriends / graph->userCount);
        printf("最多好友数：%d（用户 %d：%s）\n",
               maxFriends, userWithMaxFriends,
               graph->users[userWithMaxFriends].name);
        printf("最少好友数：%d\n", minFriends);
    } else {
        printf("暂无用户，无法统计平均值和好友数排名。\n");
    }

    printf("==============================\n\n");
}

/* ---------- 主程序 ---------- */

int main(void) {
#ifdef _WIN32
    /* 让 Windows 控制台按 UTF-8 解释中文输入和输出。 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Graph *graph = initGraph();
    if (graph == NULL) {
        return EXIT_FAILURE;
    }

    int choice;

    printf("欢迎使用社交网络系统！\n");

    while (1) {
        showMainMenu();

        if (!readInt("请选择操作：", &choice)) {
            printf("\n检测到输入结束，程序退出。\n");
            break;
        }

        switch (choice) {
            case 1: {
                char name[MAX_NAME_LEN];
                if (!inputUserInfo(name)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }
                addUser(graph, name);
                break;
            }

            case 2: {
                int id1, id2;
                if (!readInt("请输入第一个用户 ID：", &id1) ||
                    !readInt("请输入第二个用户 ID：", &id2)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }
                addFriend(graph, id1, id2);
                break;
            }

            case 3: {
                int id1, id2;
                if (!readInt("请输入第一个用户 ID：", &id1) ||
                    !readInt("请输入第二个用户 ID：", &id2)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }
                removeFriend(graph, id1, id2);
                break;
            }

            case 4:
                displayAllUsers(graph);
                break;

            case 5: {
                int userId;
                if (!readInt("请输入用户 ID：", &userId)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }
                displayFriends(graph, userId);
                break;
            }

            case 6: {
                int fromId, toId;
                int path[MAX_USERS], pathLength = 0;

                if (!readInt("请输入起点用户 ID：", &fromId) ||
                    !readInt("请输入终点用户 ID：", &toId)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }

                int degree = findShortestPath(
                    graph, fromId, toId, path, &pathLength);
                displayPath(graph, path, pathLength, degree);
                break;
            }

            case 7: {
                int id1, id2;
                int commonFriends[MAX_USERS], count = 0;

                if (!readInt("请输入第一个用户 ID：", &id1) ||
                    !readInt("请输入第二个用户 ID：", &id2)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }

                if (!isValidUser(graph, id1) ||
                    !isValidUser(graph, id2)) {
                    printf("用户 ID 无效，或用户不存在！\n");
                    break;
                }

                findCommonFriends(graph, id1, id2, commonFriends, &count);
                printf("\n用户 %d 和用户 %d 的共同好友：\n", id1, id2);

                if (count == 0) {
                    printf("暂无共同好友。\n");
                } else {
                    for (int i = 0; i < count; ++i) {
                        int friendId = commonFriends[i];
                        printf("用户 %d：%s\n",
                               friendId, graph->users[friendId].name);
                    }
                }
                break;
            }

            case 8: {
                int userId;
                int recommendations[MAX_USERS], count = 0;

                if (!readInt("请输入用户 ID：", &userId)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }

                if (!isValidUser(graph, userId)) {
                    printf("用户 ID 无效，或用户不存在！\n");
                    break;
                }

                recommendFriends(graph, userId, recommendations, &count);
                printf("\n为用户 %d（%s）推荐的好友：\n",
                       userId, graph->users[userId].name);

                if (count == 0) {
                    printf("暂无好友推荐。\n");
                } else {
                    for (int i = 0; i < count; ++i) {
                        int candidate = recommendations[i];
                        printf("用户 %d：%s\n",
                               candidate, graph->users[candidate].name);
                    }
                }
                break;
            }

            case 9: {
                int userId;
                bool visited[MAX_USERS] = {false};
                int component[MAX_USERS], count = 0;

                if (!readInt("请输入用户 ID：", &userId)) {
                    printf("\n输入结束，程序退出。\n");
                    freeGraph(graph);
                    return EXIT_SUCCESS;
                }

                if (!isValidUser(graph, userId)) {
                    printf("用户 ID 无效，或用户不存在！\n");
                    break;
                }

                findConnectedComponent(
                    graph, userId, visited, component, &count);

                printf("\n用户 %d 所在的朋友圈（连通分量）：\n", userId);
                for (int i = 0; i < count; ++i) {
                    int memberId = component[i];
                    printf("用户 %d：%s\n",
                           memberId, graph->users[memberId].name);
                }
                break;
            }

            case 10:
                displayStatistics(graph);
                break;

            case 0:
                printf("感谢使用社交网络系统，再见！\n");
                freeGraph(graph);
                return EXIT_SUCCESS;

            default:
                printf("无效选项，请重新选择！\n");
                break;
        }
    }

    freeGraph(graph);
    return EXIT_SUCCESS;
}
