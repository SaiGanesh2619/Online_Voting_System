/* ==========================================================
   Online Voting System
   Language : C
   Data Structures Used:
     - Linked List -> Candidate list & Voter registry
     - Queue       -> Voters waiting to cast their vote
     - Stack       -> Vote transaction log (for undo / audit)
   ========================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID_LEN 20
#define MAX_NAME_LEN 50

/* ---------------------------------------------------------
   CANDIDATE LINKED LIST
   --------------------------------------------------------- */
typedef struct Candidate {
    int id;
    char name[MAX_NAME_LEN];
    int voteCount;
    struct Candidate *next;
} Candidate;

Candidate *candidateHead = NULL;

Candidate* createCandidate(int id, const char *name) {
    Candidate *newCand = (Candidate*)malloc(sizeof(Candidate));
    newCand->id = id;
    strncpy(newCand->name, name, MAX_NAME_LEN);
    newCand->voteCount = 0;
    newCand->next = NULL;
    return newCand;
}

void addCandidate(int id, const char *name) {
    Candidate *newCand = createCandidate(id, name);
    if (candidateHead == NULL) {
        candidateHead = newCand;
    } else {
        Candidate *temp = candidateHead;
        while (temp->next != NULL) temp = temp->next;
        temp->next = newCand;
    }
    printf("Candidate '%s' added with ID %d.\n", name, id);
}

Candidate* findCandidate(int id) {
    Candidate *temp = candidateHead;
    while (temp != NULL) {
        if (temp->id == id) return temp;
        temp = temp->next;
    }
    return NULL;
}

void displayCandidates() {
    printf("\n---- Candidate List ----\n");
    Candidate *temp = candidateHead;
    while (temp != NULL) {
        printf("ID: %d | Name: %s | Votes: %d\n", temp->id, temp->name, temp->voteCount);
        temp = temp->next;
    }
    printf("-------------------------\n");
}

/* ---------------------------------------------------------
   VOTER LINKED LIST (registry to prevent double voting)
   --------------------------------------------------------- */
typedef struct Voter {
    char voterId[MAX_ID_LEN];
    int hasVoted;
    struct Voter *next;
} Voter;

Voter *voterHead = NULL;

void registerVoter(const char *voterId) {
    Voter *newVoter = (Voter*)malloc(sizeof(Voter));
    strncpy(newVoter->voterId, voterId, MAX_ID_LEN);
    newVoter->hasVoted = 0;
    newVoter->next = voterHead;
    voterHead = newVoter;
    printf("Voter '%s' registered successfully.\n", voterId);
}

Voter* findVoter(const char *voterId) {
    Voter *temp = voterHead;
    while (temp != NULL) {
        if (strcmp(temp->voterId, voterId) == 0) return temp;
        temp = temp->next;
    }
    return NULL;
}

/* ---------------------------------------------------------
   QUEUE - Voters waiting in line to cast their vote
   --------------------------------------------------------- */
typedef struct QueueNode {
    char voterId[MAX_ID_LEN];
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
} Queue;

Queue voteQueue = {NULL, NULL};

void enqueueVoter(const char *voterId) {
    QueueNode *node = (QueueNode*)malloc(sizeof(QueueNode));
    strncpy(node->voterId, voterId, MAX_ID_LEN);
    node->next = NULL;
    if (voteQueue.rear == NULL) {
        voteQueue.front = voteQueue.rear = node;
    } else {
        voteQueue.rear->next = node;
        voteQueue.rear = node;
    }
    printf("Voter '%s' added to the voting queue.\n", voterId);
}

int dequeueVoter(char *outVoterId) {
    if (voteQueue.front == NULL) return 0; /* empty */
    QueueNode *temp = voteQueue.front;
    strncpy(outVoterId, temp->voterId, MAX_ID_LEN);
    voteQueue.front = voteQueue.front->next;
    if (voteQueue.front == NULL) voteQueue.rear = NULL;
    free(temp);
    return 1;
}

/* ---------------------------------------------------------
   STACK - Vote transaction log (audit trail / undo)
   --------------------------------------------------------- */
typedef struct StackNode {
    char voterId[MAX_ID_LEN];
    int candidateId;
    struct StackNode *next;
} StackNode;

StackNode *voteLogTop = NULL;

void pushVoteLog(const char *voterId, int candidateId) {
    StackNode *node = (StackNode*)malloc(sizeof(StackNode));
    strncpy(node->voterId, voterId, MAX_ID_LEN);
    node->candidateId = candidateId;
    node->next = voteLogTop;
    voteLogTop = node;
}

void displayVoteLog() {
    printf("\n---- Vote Transaction Log (most recent first) ----\n");
    StackNode *temp = voteLogTop;
    while (temp != NULL) {
        printf("Voter '%s' voted for Candidate ID %d\n", temp->voterId, temp->candidateId);
        temp = temp->next;
    }
    printf("---------------------------------------------------\n");
}

/* Undo the most recent vote (pop from stack) */
void undoLastVote() {
    if (voteLogTop == NULL) {
        printf("No votes to undo.\n");
        return;
    }
    StackNode *temp = voteLogTop;
    Candidate *cand = findCandidate(temp->candidateId);
    if (cand != NULL) cand->voteCount--;

    Voter *voter = findVoter(temp->voterId);
    if (voter != NULL) voter->hasVoted = 0;

    printf("Undo: Voter '%s' vote for Candidate ID %d has been reverted.\n",
           temp->voterId, temp->candidateId);

    voteLogTop = voteLogTop->next;
    free(temp);
}

/* ---------------------------------------------------------
   CORE VOTING LOGIC
   --------------------------------------------------------- */
void processVotingQueue() {
    char voterId[MAX_ID_LEN];
    int candidateId;

    while (dequeueVoter(voterId)) {
        Voter *voter = findVoter(voterId);
        if (voter == NULL) {
            printf("Voter '%s' is not registered. Skipping.\n", voterId);
            continue;
        }
        if (voter->hasVoted) {
            printf("Voter '%s' has already voted. Skipping.\n", voterId);
            continue;
        }

        printf("\nEnter Candidate ID for Voter '%s': ", voterId);
        scanf("%d", &candidateId);

        Candidate *cand = findCandidate(candidateId);
        if (cand == NULL) {
            printf("Invalid Candidate ID. Vote rejected.\n");
            continue;
        }

        cand->voteCount++;
        voter->hasVoted = 1;
        pushVoteLog(voterId, candidateId);
        printf("Vote cast successfully for '%s'.\n", cand->name);
    }
}

void declareResult() {
    if (candidateHead == NULL) {
        printf("No candidates available.\n");
        return;
    }
    Candidate *winner = candidateHead;
    Candidate *temp = candidateHead;
    while (temp != NULL) {
        if (temp->voteCount > winner->voteCount) winner = temp;
        temp = temp->next;
    }
    printf("\n===== ELECTION RESULT =====\n");
    displayCandidates();
    printf("Winner: %s (ID: %d) with %d votes.\n", winner->name, winner->id, winner->voteCount);
    printf("============================\n");
}

/* ---------------------------------------------------------
   MENU-DRIVEN MAIN PROGRAM
   --------------------------------------------------------- */
void showMenu() {
    printf("\n========== ONLINE VOTING SYSTEM ==========\n");
    printf("1. Add Candidate\n");
    printf("2. Register Voter\n");
    printf("3. Add Voter to Voting Queue\n");
    printf("4. Process Voting Queue (Cast Votes)\n");
    printf("5. Display Candidates & Vote Counts\n");
    printf("6. Display Vote Transaction Log\n");
    printf("7. Undo Last Vote\n");
    printf("8. Declare Result\n");
    printf("9. Exit\n");
    printf("Enter your choice: ");
}

int main() {
    int choice;
    char idBuf[MAX_ID_LEN];
    char nameBuf[MAX_NAME_LEN];
    int candId;

    do {
        showMenu();
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                printf("Enter Candidate ID: ");
                scanf("%d", &candId);
                printf("Enter Candidate Name: ");
                scanf("%s", nameBuf);
                addCandidate(candId, nameBuf);
                break;

            case 2:
                printf("Enter Voter ID: ");
                scanf("%s", idBuf);
                registerVoter(idBuf);
                break;

            case 3:
                printf("Enter Voter ID to add to queue: ");
                scanf("%s", idBuf);
                enqueueVoter(idBuf);
                break;

            case 4:
                processVotingQueue();
                break;

            case 5:
                displayCandidates();
                break;

            case 6:
                displayVoteLog();
                break;

            case 7:
                undoLastVote();
                break;

            case 8:
                declareResult();
                break;

            case 9:
                printf("Exiting Online Voting System. Goodbye!\n");
                break;

            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 9);

    return 0;
}
