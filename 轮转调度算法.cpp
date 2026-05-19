#include <stdio.h>
#include <stdlib.h>

// 进程控制块 (PCB)
typedef struct Process {
    int pid;                // 进程ID
    int arrival_time;       // 到达时间
    int burst_time;         // 总服务时间（需要运行的时间）
    int remaining_time;     // 剩余运行时间
    int finish_time;        // 完成时间
    int turnaround_time;    // 周转时间 = finish - arrival
    int waiting_time;       // 等待时间 = turnaround - burst
    int response_time;      // 响应时间（第一次获得CPU的时间 - arrival，可选）
    int first_response;     // 是否已经响应过（用于计算响应时间）
} Process;

// 就绪队列节点（链表实现）
typedef struct QueueNode {
    Process *proc;               // 指向进程的指针
    struct QueueNode *next;
} QueueNode;

// 队列结构
typedef struct {
    QueueNode *front;
    QueueNode *rear;
    int size;
} Queue;

// 初始化队列
void initQueue(Queue *q) {
    q->front = q->rear = NULL;
    q->size = 0;
}

// 判断队列是否为空
int isEmpty(Queue *q) {
    return q->size == 0;
}

// 入队（队尾添加）
void enqueue(Queue *q, Process *proc) {
    QueueNode *newNode = (QueueNode*)malloc(sizeof(QueueNode));
    newNode->proc = proc;
    newNode->next = NULL;
    if (q->rear == NULL) {
        q->front = q->rear = newNode;
    } else {
        q->rear->next = newNode;
        q->rear = newNode;
    }
    q->size++;
}

// 出队（队首删除）
Process* dequeue(Queue *q) {
    if (isEmpty(q)) return NULL;
    QueueNode *temp = q->front;
    Process *proc = temp->proc;
    q->front = q->front->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }
    free(temp);
    q->size--;
    return proc;
}

// 打印调度过程中的时间点日志
void printSchedule(int time, Process *p, int run_time, int remaining) {
    printf("时刻 %-3d : 进程 P%d 运行 %d 个单位，剩余 %d\n", time, p->pid, run_time, remaining);
}

int main() {
    int n;               // 进程个数
    int time_slice;      // 时间片大小
    printf("请输入进程个数: ");
    scanf("%d", &n);
    printf("请输入时间片大小: ");
    scanf("%d", &time_slice);

    Process *processes = (Process*)malloc(n * sizeof(Process));
    // 输入每个进程的到达时间和服务时间
    for (int i = 0; i < n; i++) {
        processes[i].pid = i + 1;
        printf("进程 P%d 的到达时间: ", i+1);
        scanf("%d", &processes[i].arrival_time);
        printf("进程 P%d 的服务时间: ", i+1);
        scanf("%d", &processes[i].burst_time);
        processes[i].remaining_time = processes[i].burst_time;
        processes[i].finish_time = 0;
        processes[i].turnaround_time = 0;
        processes[i].waiting_time = 0;
        processes[i].response_time = -1;   // -1 表示尚未响应
        processes[i].first_response = 1;
    }

    // 按到达时间排序（方便后续按时间顺序加入就绪队列）
    // 简单冒泡排序
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (processes[j].arrival_time > processes[j+1].arrival_time) {
                Process temp = processes[j];
                processes[j] = processes[j+1];
                processes[j+1] = temp;
            }
        }
    }

    Queue readyQueue;
    initQueue(&readyQueue);

    int current_time = 0;
    int completed = 0;
    int idx = 0;   // 指向下一个将要到达的进程

    // 将当前时间点所有已到达的进程加入就绪队列
    while (idx < n && processes[idx].arrival_time <= current_time) {
        enqueue(&readyQueue, &processes[idx]);
        idx++;
    }

    printf("\n========== 调度过程 ==========\n");

    // 轮转调度主循环
    while (completed < n) {
        if (isEmpty(&readyQueue)) {
            // 就绪队列为空，直接跳转到下一个进程到达的时间
            if (idx < n) {
                current_time = processes[idx].arrival_time;
                while (idx < n && processes[idx].arrival_time <= current_time) {
                    enqueue(&readyQueue, &processes[idx]);
                    idx++;
                }
            }
            continue;
        }

        // 取出队首进程
        Process *p = dequeue(&readyQueue);
        if (p == NULL) continue;

        // 记录响应时间（第一次获得CPU）
        if (p->first_response) {
            p->response_time = current_time - p->arrival_time;
            p->first_response = 0;
        }

        // 本次可运行的时间 = min(时间片, 剩余时间)
        int run_time = (p->remaining_time < time_slice) ? p->remaining_time : time_slice;
        // 模拟运行
        current_time += run_time;
        p->remaining_time -= run_time;

        // 打印调度信息
        printSchedule(current_time, p, run_time, p->remaining_time);

        // 在运行期间，可能有新进程到达（在时间区间 (current_time - run_time, current_time] 内到达）
        // 注意：新进程到达时间必须小于等于当前时间，并且还未入队
        // 由于我们模拟时是一次性运行完一个时间片，需要把运行期间到达的进程加入队列
        while (idx < n && processes[idx].arrival_time <= current_time) {
            enqueue(&readyQueue, &processes[idx]);
            idx++;
        }

        // 检查当前进程是否完成
        if (p->remaining_time == 0) {
            // 进程完成
            p->finish_time = current_time;
            p->turnaround_time = p->finish_time - p->arrival_time;
            p->waiting_time = p->turnaround_time - p->burst_time;
            completed++;
        } else {
            // 未完成，放回队尾
            enqueue(&readyQueue, p);
        }

        // 每次放回队尾后，再次检查后续是否有进程在刚才运行期间到达（其实上面已经检查过，但若运行期间未检查完，继续）
        while (idx < n && processes[idx].arrival_time <= current_time) {
            enqueue(&readyQueue, &processes[idx]);
            idx++;
        }
    }

    // 输出结果
    printf("\n========== 调度结果 ==========\n");
    printf("进程\t到达时间\t服务时间\t完成时间\t周转时间\t等待时间\t响应时间\n");
    double total_turnaround = 0, total_waiting = 0, total_response = 0;
    for (int i = 0; i < n; i++) {
        printf("P%d\t%d\t\t%d\t\t%d\t\t%d\t\t%d\t\t%d\n",
               processes[i].pid,
               processes[i].arrival_time,
               processes[i].burst_time,
               processes[i].finish_time,
               processes[i].turnaround_time,
               processes[i].waiting_time,
               processes[i].response_time);
        total_turnaround += processes[i].turnaround_time;
        total_waiting += processes[i].waiting_time;
        total_response += processes[i].response_time;
    }
    printf("平均周转时间: %.2f\n", total_turnaround / n);
    printf("平均等待时间: %.2f\n", total_waiting / n);
    printf("平均响应时间: %.2f\n", total_response / n);

    free(processes);
    return 0;
}
