#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>
#include<fcntl.h>
#include<sys/stat.h>
#include<sys/types.h>
#include<io.h>

#define WAL_FILE "wal.txt"
#define DB_FILE "db.txt"

int get_transcation_id(){
     return (int)time(NULL);
}

void append_line(const char *fileName, const char *line, int dofsync){
     int fd = open(fileName, O_CREAT | O_WRONLY | O_APPEND, 0644);
     if(fd<0)
     {
          perror("file open");
          return;
     }

     write(fd, line, strlen(line));
     write(fd, "\n", 1);
     if(dofsync) _commit(fd);
     close(fd);
}

void crash_before_commit(const char *key, const char *value){
     int tnxId = get_transcation_id();
     char buffer[256];
     snprintf(buffer, sizeof(buffer), "transaction %d BEGIN", tnxId);
     append_line(WAL_FILE, buffer, 1);

     snprintf(buffer, sizeof(buffer), "SET %s %s", key, value);
     append_line(WAL_FILE, buffer, 1);
     exit(0);
     snprintf(buffer, sizeof(buffer), "TRANSACTION %d COMMIT", tnxId);
     append_line(WAL_FILE, buffer, 1);
     
     printf("Simulated crash after WAL write (not applied to DB)\n");
}

void crash_after_wal(const char *key, const char *value){
     int tnxId = get_transcation_id();
     char buffer[256];
     snprintf(buffer, sizeof(buffer), "transaction %d BEGIN", tnxId);
     append_line(WAL_FILE, buffer, 1);

     snprintf(buffer, sizeof(buffer), "SET %s %s", key, value);
     append_line(WAL_FILE, buffer, 1);

     snprintf(buffer, sizeof(buffer), "TRANSACTION %d COMMIT", tnxId);
     append_line(WAL_FILE, buffer, 1);
     
     printf("Simulated crash after WAL write (not applied to DB)\n");
     exit(0);
}


void recover(){
     FILE *wal = fopen(WAL_FILE, "r");
    if (!wal) {
        printf("No WAL file found. Nothing to recover.\n");
        return;
    }

    FILE *db = fopen(DB_FILE, "a");
    if (!db) {
        perror("fopen db.txt");
        exit(1);
    }

    int in_txn = 0;
    int committed = 0;
    char line[256], key[126], val[126];

    while(fgets(line, sizeof(line), wal)!=NULL)
    {
          if(strstr(line, "BEGIN"))
          {
               in_txn = 1;
               committed = 0;
          }
          else if (strncmp(line, "SET", 3) == 0 && in_txn) {
            sscanf(line, "SET %127s %127s", key, val);
          }
          else if(strstr(line, "COMMIT") && in_txn)
          {
               committed = 1;
               fprintf(db, "%s=%s\n", key, val);
               fflush(db);
               _commit(fileno(db));
               in_txn = 0;
          }
     }
     fclose(wal);
     fclose(db);
     printf("Recovery complete. Applied committed transactions to db.txt\n");
}

void display_wal_db(){
     printf("------WAL DATA---------\n");

     FILE *fp;
     fp = fopen(WAL_FILE, "r");

     if(fp==NULL)
     {
          printf("No wal file\n");
          return;
     }

     char ch ;
     while((ch = fgetc(fp)) != EOF)
     {
          putchar(ch);
     }
     fclose(fp);
     printf("--------- DB FILE --------------\n");
     FILE *fp_db = fopen(DB_FILE, "r");

     if(fp_db==NULL){
          printf("No db file\n");
          return;
     }
     char t;
     while((t = fgetc(fp_db))!=EOF)
     {
          putchar(t);
     }
     fclose(fp_db);
     printf("\n");
}

int main(int argc, const char *argv[]){
     if (argc < 2) {
        printf("Usage:\n");
        printf("  %s crash-after-wal <key> <val>\n", argv[0]);
        printf("  %s recover\n", argv[0]);
        printf("  %s display\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "crash-after-wal") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Usage: %s crash-after-wal <key> <val>\n", argv[0]);
            return 1;
        }
        crash_after_wal(argv[2], argv[3]);
    }else if (strcmp(argv[1], "crash-before-commit") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Usage: %s crash-after-wal <key> <val>\n", argv[0]);
            return 1;
        }
        crash_before_commit(argv[2], argv[3]);
    } 
    else if (strcmp(argv[1], "recover") == 0) {
        recover();
    } else if (strcmp(argv[1], "display_wal_db") == 0) {
        display_wal_db();
    } else {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
    }
    return 0;
}