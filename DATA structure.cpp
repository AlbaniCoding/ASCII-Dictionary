#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <malloc.h>
#define LIMIT 21
#define FILENAME "KAMUS.txt"

char stemp[74],log[74];
char searchbar[LIMIT];
char english[LIMIT];
char bahasa[LIMIT];

void result(char word[]){
	puts(word);
}

int hash(char x){
	return toupper(x) - 'A';
}

struct trie{
	char chr;
	bool hasword;
	char translation[LIMIT];
	struct trie* edge[26];
} *hashmap[26];

struct trie* trienode(char x,char translation[]){
	struct trie* node = (struct trie*)malloc(sizeof(struct trie));
	node->chr = x;
	node->hasword = false;
	for(int i = 0; i < 26; i++) node->edge[i] = NULL;
	return node;
}

void insert(struct trie *curr, char *p, char translation[]){
	int index = hash(*p);
	if(index >= 0){
		if(curr->edge[index] == NULL){
			curr->edge[index] = trienode(*p,translation);
		}
	}
	if(*p == NULL) {
		curr->hasword = true;
		strcpy(curr->translation,translation);
	}
	else insert(curr->edge[index],p+1,translation);
}

void find(struct trie* curr,int x){
	if(curr == NULL) return;
	if(curr->hasword){
		stemp[x] = '\0';
		result(stemp);
	}
	for(int i = 0; i < 26; i++){
		if(curr->edge[i] != NULL){
			stemp[x] = curr->edge[i]->chr;
			find(curr->edge[i],x+1); 
		}
	}
}

void search(char word[]){
	int n = strlen(word);
	struct trie* curr = hashmap[hash(word[0])];
	bool okay = true;
	strcpy(stemp, word);
	for(int i = 0; i < n && okay == true; i++){
		if(curr->edge[hash(word[i])] == NULL) okay = false;
		else curr = curr->edge[hash(word[i])];
	}
	if(okay) find(curr,n);
}

void deletetrie(char en[]){
	int n = strlen(en);
	struct trie* curr = hashmap[hash(en[0])];
	bool okay = true;
	for(int i = 0; i < n && okay == true; i++){
		if(curr->edge[hash(en[i])] == NULL) okay = false;
		else curr = curr->edge[hash(en[i])];
	}
	curr->hasword = false;
}

void translate(char word[]){
	int n = strlen(word);
	struct trie* curr = hashmap[hash(word[0])];
	bool okay = true;
	for(int i = 0; i < n && okay == true; i++){
		if(curr->edge[hash(word[i])] == NULL) okay = false;
		else curr = curr->edge[hash(word[i])];
	}
	if(okay){
		strcpy(bahasa,curr->translation);
	}
	else {
		strcpy(bahasa,"NOT FOUND");
	}
}


void reformat(char en[], char id[]){
	sprintf(stemp,"%s#%s",id,en);
}


int delete_line_from_file(const char *filename, const char *target_line) {
    FILE *fp_in = fopen(filename, "r");
    if (fp_in == NULL) {
        perror("Error opening input file");
        return 1;
    }

    FILE *fp_out = fopen("temp.txt", "w");
    if (fp_out == NULL) {
        perror("Error creating temp file");
        fclose(fp_in);
        return 1;
    }

    char line[256];
    int line_deleted = 0;

    while (fgets(line, sizeof(line), fp_in)) {
        // Remove newline character for comparison
        line[strcspn(line, "\n")] = '\0';

        if (strcmp(line, target_line) != 0) {
            fprintf(fp_out, "%s\n", line);
        } else {
            line_deleted = 1;  // Found and skipped the target line
        }
    }

    fclose(fp_in);
    fclose(fp_out);
	FILE* p;
    if (line_deleted) {
        remove(filename);
        rename("temp.txt", filename);
    } else {
        remove("temp.txt");  // Clean up if no deletion occurred
    }
	pclose(p);
    return line_deleted ? 0 : 2;  // 0 = success, 2 = target not found
}

int append_line_to_file(const char *filename, const char *line_to_add) {
    FILE *fp = fopen(filename, "a");  // Open in append mode
    if (fp == NULL) {
        perror("Error opening file for appending");
        return 1;
    }

    fprintf(fp, "%s\n", line_to_add);
    fclose(fp);
    return 0;
}

struct LL{
	bool del;
	char en[LIMIT];
	char id[LIMIT];
	struct LL* next;
};

struct LL* LLnode(bool del,char en[], char id[]){
	struct LL* llnode = (struct LL*)malloc(sizeof(LL));
	llnode->del = del;
	llnode->next = NULL;
	strcpy(llnode->en, en);
	strcpy(llnode->id, id);
	return llnode;
}

struct LL* Qhead = NULL;
struct LL* Qtail = NULL;
struct LL* Stack = NULL;

void enqueue(bool del, char en[], char id[]){
	if(Qhead == NULL){
		Qhead = LLnode(del,en,id);
		Qtail = Qhead;
	}
	else {
		Qtail->next = LLnode(del,en,id);
		Qtail = Qtail->next;
	}
}

void dequeue(){
	if(Qhead == NULL) return;
	struct LL* temp = Qhead;
	reformat(Qhead->en, Qhead->id);
	if(Qhead->del){
		delete_line_from_file(FILENAME,stemp);
	}
	else {
		append_line_to_file(FILENAME,stemp);
	}
	Qhead = Qhead->next;
	free(temp);
}

void push(bool del, char en[], char id[]){
	if(Stack == NULL){
		Stack = LLnode(del,en,id);
	}
	else {
		struct LL* temp = LLnode(del,en,id);
		temp->next = Stack;
		Stack = temp;
	}
}

void pop(){
	if(Stack == NULL) return;
	sprintf(log,"Undoing: %s %s#%s",(Stack->del) ? "Deleting" : "Adding", Stack->en, Stack->id);
	struct LL* temp = Stack;
	enqueue(!Stack->del,Stack->en,Stack->id);
	if(Stack->del){
		insert(hashmap[hash(Stack->en[0])], Stack->en, Stack->id);
	}
	else {
		deletetrie(Stack->en);
	}
	Stack = Stack->next;
	free(temp);
}

void add(char en[], char id[]){
	sprintf(log,"Adding: %s#%s",en,id);
	insert(hashmap[hash(en[0])],en,id);
	push(false,en,id);
	enqueue(false,en,id);
}

void delentry(char en[],char id[]){
	sprintf(log,"Deleting: %s Meaning: %s",en,id);
	deletetrie(en);
	push(true,en,id);
	enqueue(true,en,id);
}

void undo(){
	if(Stack == NULL) strcpy(log,"Nothing to undo");
	pop();
}

void save(){
	strcpy(log,"Saved");
 	while(Qhead != NULL) dequeue();
}

int main() {
    int choice;
    char en[LIMIT], id[LIMIT];

    // Initialize hashmap
    for (int i = 0; i < 26; i++) {
        hashmap[i] = trienode('a' + i, "");
    }

    do {
        printf("\n===== Dictionary Menu =====\n");
        printf("1. Add Word\n");
        printf("2. Delete Word\n");
        printf("3. Search Words by Prefix\n");
        printf("4. Translate English to Indonesian\n");
        printf("5. Undo Last Operation\n");
        printf("6. Save Changes\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        getchar(); // Consume newline left by scanf

        switch (choice) {
            case 1:
                printf("Enter English word: ");
                fgets(en, LIMIT, stdin);
                en[strcspn(en, "\n")] = 0;

                printf("Enter Indonesian meaning: ");
                fgets(id, LIMIT, stdin);
                id[strcspn(id, "\n")] = 0;

                add(en, id);
                printf("%s\n", log);
                break;

            case 2:
                printf("Enter English word to delete: ");
                fgets(en, LIMIT, stdin);
                en[strcspn(en, "\n")] = 0;

                translate(en);
                if (strcmp(bahasa, "NOT FOUND") == 0) {
                    printf("Word not found.\n");
                } else {
                    delentry(en, bahasa);
                    printf("%s\n", log);
                }
                break;

            case 3:
                printf("Enter English prefix: ");
                fgets(en, LIMIT, stdin);
                en[strcspn(en, "\n")] = 0;

                printf("Words found:\n");
                search(en);
                break;

            case 4:
                printf("Enter English word to translate: ");
                fgets(en, LIMIT, stdin);
                en[strcspn(en, "\n")] = 0;

                translate(en);
                printf("Translation: %s\n", bahasa);
                break;

            case 5:
                undo();
                printf("%s\n", log);
                break;

            case 6:
                save();
                printf("%s\n", log);
                break;

            case 7:
                printf("Exiting program...\n");
                break;

            default:
                printf("Invalid choice. Try again.\n");
        }
    } while (choice != 7);

    return 0;
}


