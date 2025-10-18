#include <conio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <windows.h>
#include <stdio.h>
#define LIMIT 21
#define FILENAME "KAMUS.txt"
//#define gotoxy(y,x) printf("\033[%d;%dH", (y), (x))
//Array penyimpan template tampilan
char screen[30][74];
char searchbar[LIMIT] = " Type Here";
char english[LIMIT] = " Type Here";
char bahasa[LIMIT] = " Type Here";
char stemp[74];
bool on = true;
char log[74] = "Use WASD or Arrow to move and press space or enter";

//Numerasi semua posisi cursor yang mungkin
enum cursorstate{
	A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Y,Z,
	Esc,
	First,
	Prev,
	Next,
	End,
	Save,
	Add,
	Delete,
	Undo,
	Search,
	En,
	Id,
	Enter,
	Box
};
//variabel posisi cursor
int state = Esc;
//Struct untuk double linked list
struct DLL {
	char word[LIMIT];
	struct DLL *prev;
	struct DLL *next;
};

struct DLL* DLLnode(char word[]){
	struct DLL* newnode = (struct DLL*)malloc(sizeof(struct DLL));
	strcpy(newnode->word,word);
	newnode->prev = NULL;
	newnode->next = NULL;
	return newnode;
}

struct DLL* DLLhead = NULL;
struct DLL* DLLtail = NULL;
struct DLL* pos = NULL;
int amount = 0;
int pages = 1;
int page = 1;

void DLLinsert(char word[]){
	amount++;
	if(DLLhead == NULL){
		DLLhead = DLLnode(word);
		DLLtail = DLLhead;
		pos = DLLhead;
	}
	else {
		DLLtail->next = DLLnode(word);
		DLLtail->next->prev = DLLtail;
		DLLtail = DLLtail->next;
	}
}

void result(char word[]){
	DLLinsert(word);
}

void empty(){
	if(DLLhead == NULL) return;
	amount = 0;
	pages = 1;
	page = 1;
	if(DLLhead->next == NULL){
		free(DLLhead);
		DLLhead = NULL;
		DLLtail = NULL;
		pos = NULL;
		return;
	}
	pos = DLLhead->next;
	while(pos->next != NULL){
		free(pos->prev);
		pos = pos->next;
	}
	free(pos->prev);
	free(pos);
	DLLhead = NULL;
	DLLtail = NULL;
	pos = NULL;
}

//Function untuk menyimpan teks di variabel screen
void replace(int y, int x, char text[]){
	int index = strlen(text);
	while(index--) screen[y][x + index] = text[index];
}

void take(int y, int x){
	for(int i = 0; i < LIMIT - 1; i++){
		stemp[i] = screen[y][x + i - 1];
	}
	for(int i = LIMIT; i != 0; i--){
		if(isalpha(stemp[i])){
			stemp[i + 1] = '\0';
			break;
		}
	}
}

void gotoxy(int y, int x) {
    COORD coord;
    coord.X = x - 1;
    coord.Y = y - 1;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}
//mendisplaykan variabel screen
void display(){
	replace(3,50,searchbar);
	replace(28,41,english);
	replace(28,58,bahasa);
	if(DLLhead != NULL){
		struct DLL* temp = pos;
		pages = (amount / 66);
		if(amount % 66 != 0) pages++;
		screen[3][26] = (page / 10 + '0');
		screen[3][27] = (page % 10 + '0');
		screen[3][29] = (pages / 10 + '0');
		screen[3][30] = (pages % 10 + '0');
		for(int i = 0; i < 66; i++){
			replace(5 + (i % 22),9 + (21 * (i / 22)), temp->word);
			if(temp->next != NULL){
				temp = temp->next;
			}
			else {
				break;
			}
		}
	}
	if(state >= A && state <= Z){
		screen[state+3][1] = '[';
		screen[state+3][7] = ']';
	}
	if(state == Esc) replace(1,1,"[ ESC ]");
	if(state == First)replace(3,9,"[<<]");
	if(state == Prev) replace(3,14,"[<]");
	if(state == Next) replace(3,33,"[>]");
	if(state == End) replace(3,37,"[>>]");
	if(state == Save)replace(28,9,"[Save]");
	if(state == Add)replace(28,16,"[Add]");
	if(state == Delete)replace(28,22,"[Delete]");
	if(state == Undo) replace(28,31,"[Undo]");
	if(state == Search)replace(3,50,"[           ]");
	if(state == En)replace(28,41,"[           ]");
	if(state == Id)replace(28,58,"[           ]");
	if(state == Enter) {
		screen[3][64] = '[';
		screen[3][70] = ']';
	}
	for(int i = 0; i < 30; i++) printf(screen[i]);
	printf("%s",log);
	if(state >= Box){
		gotoxy((state - Box) % 22 + 5 ,(state - Box) / 22 * 21 + 10); 
		take((state - Box) % 22 + 5 ,(state - Box) / 22 * 21 + 10);
		printf("\033[5m%s", stemp);
		gotoxy((state - Box) % 22 + 5,(state - Box) / 22 * 21 + 29); 
		printf("\033[0m");
	}
	
}

//hash dan tries: sistem hashnya ambil huruf pertama, terus sambungin ke tries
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
//Nama nama function dan variabel cuman demonstrasi
void undo(){
	if(Stack == NULL) strcpy(log,"Nothing to undo");
	pop();
}

void save(){
	strcpy(log,"Saved");
 	while(Qhead != NULL) dequeue();
}

void initialize(){
	for(int i = 0; i < 30; i++){
		for(int j = 0; j < 74; j++){
			screen[i][j] = ' ';
		}
		screen[i][72] = '\n';
		screen[i][73] = '\0';
	}
	for(int i = 0; i < 72; i++){
		screen[00][i] = 205;
		screen[29][i] = 205;
	}
	for(int i = 1; i < 29; i++){
		screen[i][0] = screen[i][8] = screen[i][71] = 186;
		screen[i][4] = 'A' + i - 3;
	}
	screen[0][0]  =201;
	screen[0][8]  =203;
	screen[0][71] =187;
	screen[29][0] =200;
	screen[29][8] =202;
	screen[29][71]=188;
	for(int i = 1; i < 71; i++){
		screen[2][i] = 205;
	}
	screen[2][0] = 204;
	screen[2][8] = 206;
	screen[2][71]= 185; 
	screen[4][8] = 204;
	screen[4][71]= 185;
	for(int i = 9; i < 71; i++){
		screen[4][i] = 205;
		screen[27][i] = 205;
	}
	replace(1,9,"      English to indonesian dictionary by group NUM HERE");
	replace(3,9," << | < | Pages: 00/00 | > | >> | Search:             | <----");
	screen[3][69] = 217;
	replace(28,9," Save | Add | Delete | Undo |EN:             |ID:");
	screen[27][8] = 204;
	screen[27][71]= 185;
	screen[27][15] = screen[27][21] = screen[27][30] = screen[27][37] = screen[27][54] = 203;
	screen[28][15] = screen[28][21] = screen[28][30] = screen[28][37] = screen[28][54] = 186;
	screen[29][15] = screen[29][21] = screen[29][30] = screen[29][37] = screen[29][54] = 202;
	replace(1,1,"  ESC");
	screen[2][13] = screen[2][17] = screen[2][32] = screen[2][36] = screen[2][41] = screen[2][63] = 203;
	screen[3][13] = screen[3][17] = screen[3][32] = screen[3][36] = screen[3][41] = screen[3][63] = 186;
	screen[4][13] = screen[4][17] = screen[4][32] = screen[4][36] = screen[4][41] = screen[4][63] = 202;
	screen[4][29] = screen[4][50] = 203;
	for(int i = 5; i < 27; i++){
		screen[i][29] = screen[i][50] = 186;
	}
	screen[27][29] = screen[27][50] = 202;
}

bool move(char key){
	initialize();
	if(key == ' ' && state >= A && state <= Z){
		empty();
	}
	switch(state){
		case A:
			if(key == 'w') state = Esc;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("a");
			break;
		case B:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("b");
			break;
		case C:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("c");
			break;
		case D:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("d");
			break;
		case E:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("e");
			break;
		case F:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("f");
			break;
		case G:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("g");
			break;
		case H:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("h");
			break;
		case I:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("i");
			break;
		case J:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("j");
			break;
		case K:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("k");
			break;
		case L:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("l");
			break;
		case M:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = First;
			if(key == ' ') search("m");
			break;
		case N:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("n");
			break;
		case O:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("o");
			break;
		case P:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("p");
			break;
		case Q:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("q");
			break;
		case R:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("r");
			break;
		case S:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("s");
			break;
		case T:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("t");
			break;
		case U:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("u");
			break;
		case V:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("a");
			break;
		case W:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("w");
			break;
		case X:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("x");
			break;
		case Y:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("y");
			break;
		case Z:
			if(key == 'w') state = state - 1;
			if(key == 's') state = state + 1;
			if(key == 'd') state = Save;
			if(key == ' ') search("z");
			break;
		case Esc:
			if(key == 's') state = A;
			if(key == 'd') state = First;
			if(key == ' ') on = false;
			break;
		case First:
			if(key == 'a') state = A;
			if(key == 's') state = Box;
			if(key == 'd') state = Prev;
			if(key == ' ') {
				page = 1;
				pos = DLLhead;
			}
			break;
		case Prev:
			if(key == 'a') state = First;
			if(key == 's') state = Box;
			if(key == 'd') state = Next;
			if(key == ' ') {
				if(page - 1 != 0) page--;
				else return 0;
				for(int i = 0; i < 66; i++){
					pos = pos->prev;
				}
			}
			break;
		case Next:
			if(key == 'a') state = Prev;
			if(key == 's') state = Box;
			if(key == 'd') state = End;
			if(key == ' ') {
				if(page + 1 <= pages) page++;
				else return 0;
				for(int i = 0; i < 66; i++){
					pos = pos->next;
				}
			}
			break;
		case End:
			if(key == 'a') state = Next;
			if(key == 's') state = Box;
			if(key == 'd') state = Search;
			if(key == ' ') {
				page = pages;
				pos = DLLtail;
				if(amount % 66 != 0){
					for(int i = 0; i < (amount % 66) - 1; i++){
						pos = pos->prev;
					}
				}
				else for(int i = 0; i < 65; i++){
					pos = pos->prev;
				}
			}
			break;
		case Search:
			if(key == 'a') state = End;
			if(key == 's') state = Box;
			if(key == 'd') state = Enter;
			if(key == ' ') {
				state = Enter;
				system("cls");
				searchbar[0] = '\0';
				display();
				gotoxy(3,51);
				scanf("%s",&searchbar);
			}
			break;
		case Save:
			if(key == 'w') state = Box;
			if(key == 'a') state = Z;
			if(key == 'd') state = Add;
			if(key == ' ') save();
			break;
		case Add:
			if(key == 'w') state = Box;
			if(key == 'a') state = Save;
			if(key == 'd') state = Delete;
			if(key == ' ') add(english,bahasa);
			break;
		case Delete:
			if(key == 'w') state = Box;
			if(key == 'a') state = Add;
			if(key == 'd') state = Undo;
			if(key == ' ') {
				translate(english);
				delentry(english,bahasa);
			}
			break;
		case Undo:
			if(key == 'w') state = Box;
			if(key == 'a') state = Delete;
			if(key == 'd') state = En;
			if(key == ' ') undo();
			break;
		case En:
			if(key == 'w') state = Box;
			if(key == 'a') state = Undo;
			if(key == 'd') state = Id;
			if(key == ' ') {
				state = Id;
				system("cls");
				english[0] = '\0';
				display();
				gotoxy(28,42);
				scanf("%s",&english);
			}
			break;
		case Id: 
			if(key == 'w') state = Box;
			if(key == 'a') state = En;
			if(key == ' ') {
				state = En;
				system("cls");
				bahasa[0] = '\0';
				display();
				gotoxy(28,59);
				scanf("%s",&bahasa);
			}
			break;
		case Enter:
			if(key == 'w') state = Box;
			if(key == 'a') state = Search; 
			if(key == ' ') {
				empty();
				search(searchbar);
			}
			break;
		default:
			if(key == 'w') state--;
			if(key == 'a') state -= 22;
			if(key == 's') state++;
			if(key == 'd') state += 22;
			if(key == ' ') {
				strcpy(english,stemp);
				translate(english);
			}
			break;
	}
	if(state - Box >= 66) state = Id;
}

int main(){
	for(int i = 0; i < 26; i++) hashmap[i] = trienode(i + 'a',"NONE");
	FILE* f = fopen(FILENAME,"r");
	char en[LIMIT], id[LIMIT];
	while(fscanf(f,"%[^#]#%[^\n]\n",id,en) != EOF){
		insert(hashmap[hash(en[0])],en,id);
	}
	fclose(f);
	for(int i = 0; i < 26; i++){
		stemp[0] = i + 'a';
		stemp[1] = '\0';
		search(stemp);
	}
	char key;
	initialize();
	while(on){
		display();
		key = getch();
		move(key);
		system("cls");
	}
	return 0;
}
