#ifndef __CRC_H
#define __CRC_H
#include "stdio.h"	
#include "main.h"
//#include "sys.h" 
extern const unsigned char chCRCHTalbe[];
extern const unsigned char chCRCLTalbe[];
extern uint16_t chCRC; 
unsigned short CRC16_1(unsigned char * pchMsg, unsigned short wDataLen,uint16_t chCRC);
#endif
