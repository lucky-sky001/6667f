#include "sqlite3.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>
#include "database.h"

#define DATABASE_TABLE "faceinfo"
#define BAK_PATH "/userdata/"
#define DATABASE_PATH BAK_PATH "/faceinfo.db"
#define NAME_LEN 512



static sqlite3 *g_db = NULL;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

//数据库初始化，打开或创建表格
int database_init(void)
{
    char *err;
    char cmd[256];

    if (sqlite3_open(DATABASE_PATH, &g_db) != SQLITE_OK) {
        printf("%s open database %s failed!\n", __func__, DATABASE_PATH);
        return -1;
    }
    snprintf(cmd, sizeof(cmd),
             "CREATE TABLE IF NOT EXISTS %s (face_id int primary key,idCard varchar(255),phone varchar(255),specialOperationCertificate varchar(255),name varchar(255),imagepath varchar(255),imagehttp varchar(255),regTime varchar(255),gender int)",
             DATABASE_TABLE);
    if (sqlite3_exec(g_db, cmd, 0, 0, &err) != SQLITE_OK) {
        sqlite3_close(g_db);
        g_db = NULL;
        printf("%s create table %s failed!\n", __func__, DATABASE_TABLE);
        return -1;
    }


    return 0;
}
FACE_INFO_S* database_get_data(int *count)  
{  
    char cmd[256];  
    sqlite3_stmt *stat = NULL;  
    FACE_INFO_S *face_info_array = NULL;  
    int index = 0;  
  
    pthread_mutex_lock(&g_mutex);  
  
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s;", DATABASE_TABLE);  
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {  
        pthread_mutex_unlock(&g_mutex);  
        *count = 0;  
        return NULL;  
    }  
  
    // First pass to count the number of rows  
    int row_count = 0;  
    while (sqlite3_step(stat) == SQLITE_ROW) {  
        row_count++;  
    }  
    sqlite3_reset(stat);  // Reset the statement to be re-executed  
  
    // Allocate memory for the array of FACE_INFO_S structures  
    face_info_array = (FACE_INFO_S*)malloc((*count) * sizeof(FACE_INFO_S));  
    if (!face_info_array) {  
        pthread_mutex_unlock(&g_mutex);  
        *count = 0;  
        return NULL;  
    }  
  
    // Second pass to fill the data  
    while (sqlite3_step(stat) == SQLITE_ROW) {  
        FACE_INFO_S *face_info = &face_info_array[index];  
  
        face_info->face_id = sqlite3_column_int(stat, 0);  
        strncpy(face_info->idCard, (const char*)sqlite3_column_text(stat, 1), sizeof(face_info->idCard) - 1);  
        strncpy(face_info->phone, (const char*)sqlite3_column_text(stat, 2), sizeof(face_info->phone) - 1);  
        strncpy(face_info->specialOperationCertificate, (const char*)sqlite3_column_text(stat, 3), sizeof(face_info->specialOperationCertificate) - 1);  
        strncpy(face_info->name, (const char*)sqlite3_column_text(stat, 4), sizeof(face_info->name) - 1);  
        strncpy(face_info->imagepath, (const char*)sqlite3_column_text(stat, 5), sizeof(face_info->imagepath) - 1);  
        strncpy(face_info->imagehttp, (const char*)sqlite3_column_text(stat, 6), sizeof(face_info->imagehttp) - 1);  
        strncpy(face_info->regTime, (const char*)sqlite3_column_text(stat, 7), sizeof(face_info->regTime) - 1);  
        face_info->gender = sqlite3_column_int(stat, 8);  
  
        index++;  
    }  
  
    sqlite3_finalize(stat);  
    pthread_mutex_unlock(&g_mutex);  
  
    *count = row_count;  
    return face_info_array;  
}  
  
// Remember to free the allocated memory after use  
void free_face_info_array(FACE_INFO_S *face_info_array, int count)  
{  
    if (face_info_array) {  
        free(face_info_array);  
    }  
}

//退出数据库操作
void database_exit(void)
{
    sqlite3_close(g_db);

}
//重置数据库  删除数据库文件重新初始化
void database_reset(void)
{
    pthread_mutex_lock(&g_mutex);
    database_exit();
    unlink(DATABASE_PATH);
    database_init();
    pthread_mutex_unlock(&g_mutex);
}

//数据库数据插入，插入指定表格内一组数据
int database_insert(FACE_INFO_S faceinfo)
{
    char cmd[1024];
    sqlite3_stmt *stat = NULL;
    pthread_mutex_lock(&g_mutex);
    snprintf(cmd, sizeof(cmd), "REPLACE INTO %s VALUES('%d','%s','%s','%s','%s','%s','%s','%s','%d');", DATABASE_TABLE, faceinfo.face_id,faceinfo.idCard,faceinfo.phone,faceinfo.specialOperationCertificate,faceinfo.name,faceinfo.imagepath,faceinfo.imagehttp,faceinfo.regTime, faceinfo.gender);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return -1;
    }
    sqlite3_exec(g_db, "begin transaction", NULL, NULL, NULL);
    sqlite3_step(stat);
    sqlite3_finalize(stat);
    sqlite3_exec(g_db, "commit transaction", NULL, NULL, NULL);
    pthread_mutex_unlock(&g_mutex);

    return 0;
}

/*
bool database_is_name_exist(const char *name)
{
    bool exist = false;
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;

    pthread_mutex_lock(&g_mutex);
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s WHERE name = '%s' LIMIT 1;", DATABASE_TABLE, name);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return false;
    }
    ret = sqlite3_step(stat);
    if (ret == SQLITE_ROW)
        exist = true;
    else
        exist = false;
    sqlite3_finalize(stat);
    pthread_mutex_unlock(&g_mutex);

    return exist;
}

bool database_find_name_for_imagepath(char *name, char *imagepath, size_t size)
{
    bool exist = false;
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;

    memset(imagepath, 0, size);
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s WHERE name = %s LIMIT 1;", DATABASE_TABLE, name);
    pthread_mutex_lock(&g_mutex);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return false;
    }
    ret = sqlite3_step(stat);
    if (ret == SQLITE_ROW) {
        const char *n = (const char *)sqlite3_column_text(stat, 4);
        size_t s = sqlite3_column_bytes(stat, 4);
        if (s <= size)
            strncpy(imagepath, n, size - 1);
        exist = true;
    } else {
        exist = false;
    }
    sqlite3_finalize(stat);
    pthread_mutex_unlock(&g_mutex);

    return exist;
}
int database_find_name_for_id(char *name)
{
    bool exist = false;
	int id  = -1;
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s WHERE name = %s LIMIT 1;", DATABASE_TABLE, name);
    pthread_mutex_lock(&g_mutex);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return false;
    }
    ret = sqlite3_step(stat);
    if (ret == SQLITE_ROW) {
        id  = sqlite3_column_int(stat, 0);
        exist = true;
    } else {
        exist = false;
    }
    sqlite3_finalize(stat);
    pthread_mutex_unlock(&g_mutex);

    return id;
}
bool database_is_id_exist(char* idCard, char *name, size_t size)
{
    bool exist = false;
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;

    memset(name, 0, size);
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s WHERE idCard = %s LIMIT 1;", DATABASE_TABLE, idCard);
    pthread_mutex_lock(&g_mutex);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return false;
    }
    ret = sqlite3_step(stat);
    if (ret == SQLITE_ROW) {
        const char *n =(const char *)sqlite3_column_text(stat, 4);
        size_t s = sqlite3_column_bytes(stat,4);
        if (s <= size)
            strncpy(name, n, size - 1);
        exist = true;
    } else {
        exist = false;
    }
    sqlite3_finalize(stat);
    pthread_mutex_unlock(&g_mutex);

    return exist;
}



*/

int database_get_user_name_id(void)
{
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;
    int id = 0;
    int max_id = 0;
    int ret_id = 0;

    pthread_mutex_lock(&g_mutex);
    snprintf(cmd, sizeof(cmd), "SELECT * FROM %s where face_id=(select max(face_id) from %s);",
             DATABASE_TABLE, DATABASE_TABLE);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return -1;
    }
    while (1) {
        ret = sqlite3_step(stat);
        if (ret != SQLITE_ROW)
            break;
        max_id = sqlite3_column_int(stat,0);
    }
    sqlite3_finalize(stat);
	printf("max_id=%d\n", max_id);
    if (max_id < 0) {
        pthread_mutex_unlock(&g_mutex);
        return -2;
    }
    ret_id = max_id+1;
    pthread_mutex_unlock(&g_mutex);
	printf("max_id=%d\n", ret_id);
    return ret_id;
}
//数据库数据计数
int database_record_count(void)
{
    int ret = 0;
    char cmd[256];
    sqlite3_stmt *stat = NULL;

    pthread_mutex_lock(&g_mutex);
    snprintf(cmd, sizeof(cmd), "SELECT COUNT(*) FROM %s;", DATABASE_TABLE);
    if (sqlite3_prepare(g_db, cmd, -1, &stat, 0) != SQLITE_OK) {
        pthread_mutex_unlock(&g_mutex);
        return 0;
    }
    if (sqlite3_step(stat) == SQLITE_ROW)
        ret = sqlite3_column_int(stat, 0);
    sqlite3_finalize(stat);
    pthread_mutex_unlock(&g_mutex);

    return ret;
}

//数据库 根据idcard删除数据
void database_delete(char* idCard)
{
    char cmd[256];

    pthread_mutex_lock(&g_mutex);
    snprintf(cmd, sizeof(cmd), "DELETE FROM %s WHERE idCard = %s;", DATABASE_TABLE, idCard);
    sqlite3_exec(g_db, "begin transaction", NULL, NULL, NULL);
    sqlite3_exec(g_db, cmd, NULL, NULL, NULL);
    sqlite3_exec(g_db, "commit transaction", NULL, NULL, NULL);
    printf("删除数据\n");
    pthread_mutex_unlock(&g_mutex);
}
