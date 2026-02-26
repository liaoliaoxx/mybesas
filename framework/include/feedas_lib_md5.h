/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/feedas_lib_md5.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/03 19:23:28
 * @brief 
 *  
 **/

#ifndef  APP_EOM_FEED_FEEDAS_INCLUDE_FEEDAS_LIB_MD5_H
#define  APP_EOM_FEED_FEEDAS_INCLUDE_FEEDAS_LIB_MD5_H

char* MDString(char* output, char* string);
char* MDFile(char* output, char* filename);

char* hmac_md5(char* output, char* text, char* key);
unsigned char* hmac_md5(unsigned char*, char*, char*);


#endif  //APP_EOM_FEED_FEEDAS_INCLUDE_FEEDAS_LIB_MD5_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
