#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define HUCRE 500
#define NX 580
#define NY 660
#define X0 0
#define Y0 300000
#define PAY 32
typedef struct { int16_t x1,y1,x2,y2; uint8_t v,alt; uint16_t yol; } Kayit;
typedef struct { char im[4]; uint32_t tarih,nx,ny; } Baslik;
