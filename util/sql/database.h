#ifndef __DATABASE_H__
#define __DATABASE_H__

#include <stdbool.h>


typedef struct 
{
	int face_id;
	char idCard[512];
	char phone[512];
	char specialOperationCertificate[512];
	char name[512];
	char imagepath[512];
	char imagehttp[512];
	char regTime[512];
	int gender;
}FACE_INFO_S;

int database_init(void);
void database_exit(void);
void database_reset(void);
int database_insert(FACE_INFO_S faceinfo);
FACE_INFO_S* database_get_data(int *count);
int database_record_count(void);
void database_delete(char* idCard);
void free_face_info_array(FACE_INFO_S *face_info_array, int count);
int database_get_user_name_id(void);
/*
bool database_is_id_exist(int id, char *name, size_t size);
bool database_find_name_for_imagepath(char *name, char *imagepath, size_t size);
int database_get_user_name_id(void);
int database_find_name_for_id(char *name);
*/
#endif
