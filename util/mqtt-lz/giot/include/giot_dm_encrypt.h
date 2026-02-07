

#ifndef _GIOT_DM_ENCRYPT_H_
#define _GIOT_DM_ENCRYPT_H_


int zl_msg_encrypt(const char *src, int len, const char *key, void *out, int* out_len);
int zl_msg_decrypt(const char *src, int len, const char *key, void *out, int* out_len);


#endif

