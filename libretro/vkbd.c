
#include "libretro.h"

#include "retroscreen.h"
#include "libretro-core.h"
#include "vkbd_def.h"
#include "graph.h"
#include "atari.h"

extern int NPAGE;
extern int KCOL;
extern int BKGCOLOR;
extern int SHIFTON;
extern int CTRLON;
/* The Atari 5200 has no keyboard, only a keypad on each controller, so it gets a single row of those keys along the bottom of the screen, plus the
 * console Reset key. The keypad layout and artwork are from the a5200 core. */
#define PAD_DIGIT_KEYS  12
#define PAD_KEYS        (PAD_DIGIT_KEYS + 1)
#define PAD_RESET_CHARS 5
#define PAD_GLYPH_W     5
#define PAD_GLYPH_H     7
#define PAD_KEY_W       11
#define PAD_KEY_H       13
#define PAD_BORDER      2
#define PAD_FRAME_W     (PAD_KEY_W + 2 * PAD_BORDER)
#define PAD_FRAME_H     (PAD_KEY_H + 2 * PAD_BORDER)
#define PAD_PITCH       (PAD_KEY_W + 3 * PAD_BORDER)
#define PAD_RESET_W     (PAD_RESET_CHARS * (PAD_GLYPH_W + 1) - 1 + 2 * PAD_BORDER)
#define PAD_WIDTH       (PAD_DIGIT_KEYS * PAD_PITCH + PAD_RESET_W + 4 * PAD_BORDER)
#define PAD_HEIGHT      (PAD_FRAME_H + 2 * PAD_BORDER)

typedef struct
{
   unsigned char rows[PAD_GLYPH_H];
   int val;
} Padkey;

static const Padkey pad_keys[PAD_DIGIT_KEYS] = {
   { { 0x00,0x04,0x15,0x0E,0x15,0x04,0x00 }, RETROK_ASTERISK },
   { { 0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00 }, RETROK_HASH },
   { { 0x0E,0x11,0x11,0x15,0x11,0x11,0x0E }, RETROK_0 },
   { { 0x04,0x0C,0x04,0x04,0x04,0x04,0x0E }, RETROK_1 },
   { { 0x0E,0x11,0x01,0x06,0x08,0x10,0x1F }, RETROK_2 },
   { { 0x0E,0x11,0x01,0x06,0x01,0x11,0x0E }, RETROK_3 },
   { { 0x02,0x06,0x0A,0x12,0x1F,0x02,0x02 }, RETROK_4 },
   { { 0x1F,0x10,0x10,0x1E,0x01,0x11,0x0E }, RETROK_5 },
   { { 0x06,0x08,0x10,0x1E,0x11,0x11,0x0E }, RETROK_6 },
   { { 0x1F,0x01,0x02,0x02,0x04,0x04,0x08 }, RETROK_7 },
   { { 0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E }, RETROK_8 },
   { { 0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C }, RETROK_9 },
};

static const unsigned char pad_reset_label[PAD_RESET_CHARS][PAD_GLYPH_H] = {
   { 0x1E,0x11,0x11,0x1E,0x14,0x12,0x11 }, /* R */
   { 0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F }, /* E */
   { 0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E }, /* S */
   { 0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F }, /* E */
   { 0x1F,0x04,0x04,0x04,0x04,0x04,0x04 }  /* T */
};

static int keypad_only(void)
{
   return Atari800_machine_type == Atari800_MACHINE_5200;
}

int vkbd_columns(void)
{
   return keypad_only() ? PAD_KEYS : NPLGN;
}

int vkbd_rows(void)
{
   return keypad_only() ? 1 : NLIGN;
}

static void pad_fill(unsigned short *pix, int x, int y, int w, int h, unsigned short colour)
{
   int i, j;

   for (j = y; j < y + h; j++)
      for (i = x; i < x + w; i++)
         pix[j * retrow + i] = colour;
}

static void pad_glyph(unsigned short *pix, int left, int top, const unsigned char *rows, unsigned short colour)
{
   int x, y;

   for (y = 0; y < PAD_GLYPH_H; y++)
      for (x = 0; x < PAD_GLYPH_W; x++)
         if (rows[y] & (0x10 >> x))
            pad_fill(pix, left + x, top + y, 1, 1, colour);
}

static void draw_keypad(unsigned short *pix, int cursor)
{
   /* Colours of the Atari 5200 controller */
   const unsigned short text   = RGB565(31, 30, 6);
   const unsigned short button = RGB565(9, 9, 9);
   const unsigned short frame  = RGB565(5, 5, 5);
   const unsigned short select = RGB565(30, 30, 30);
   int left, top, i, c;

   if (retrow < PAD_WIDTH || retroh < PAD_HEIGHT)
      return;

   left = (retrow - PAD_WIDTH) / 2;
   top  = retroh - PAD_HEIGHT;

   pad_fill(pix, left, top, PAD_WIDTH, PAD_HEIGHT, RGB565(0, 0, 0));

   for (i = 0; i < PAD_KEYS; i++)
   {
      int key_x = left + PAD_BORDER + i * PAD_PITCH;
      int key_y = top + PAD_BORDER;
      int key_w = (i < PAD_DIGIT_KEYS) ? PAD_KEY_W : PAD_RESET_W;
      int text_x = key_x + PAD_BORDER;
      int text_y = key_y + PAD_BORDER + (PAD_KEY_H - PAD_GLYPH_H) / 2;

      pad_fill(pix, key_x, key_y, key_w + 2 * PAD_BORDER, PAD_FRAME_H,
            (i == cursor) ? select : frame);
      pad_fill(pix, key_x + PAD_BORDER, key_y + PAD_BORDER,
            key_w, PAD_KEY_H, button);

      if (i < PAD_DIGIT_KEYS)
         pad_glyph(pix, text_x + (PAD_KEY_W - PAD_GLYPH_W) / 2, text_y,
               pad_keys[i].rows, text);
      else
         for (c = 0; c < PAD_RESET_CHARS; c++)
            pad_glyph(pix, text_x + PAD_BORDER + c * (PAD_GLYPH_W + 1),
                  text_y, pad_reset_label[c], text);
   }
}

void virtual_kdb(char *buffer,int vx,int vy)
{

   int x, y, page;
   unsigned coul;

#if defined PITCH && PITCH == 4
unsigned *pix=(unsigned*)buffer;
#else
unsigned short *pix=(unsigned short *)buffer;
#endif

   if (keypad_only())
   {
      draw_keypad((unsigned short*)buffer, vx);
      return;
   }

   page = (NPAGE == -1) ? 0 : NLIGN*NPLGN;
   coul = RGB565(28, 28, 31);
   BKGCOLOR = (KCOL>0?0xFF808080:0);


   for(x=0;x<NPLGN;x++)
   {
      for(y=0;y<NLIGN;y++)
      {
         DrawBoxBmp((char*)pix,XBASE3+x*XSIDE,YBASE3+y*YSIDE, XSIDE,YSIDE, RGB565(7, 2, 1));
		 if (SHIFTON==1)
		 {
			Draw_text((char*)pix,XBASE0-2+x*XSIDE ,YBASE0+YSIDE*y,coul, BKGCOLOR ,1, 1,3,MVk[(y*NPLGN)+x+page].shift);
		 }
		 else if (CTRLON==1)
		 {
			Draw_text((char*)pix,XBASE0-2+x*XSIDE ,YBASE0+YSIDE*y,coul, BKGCOLOR ,1, 1,3,MVk[(y*NPLGN)+x+page].ctrl);
		 }
		 else
		 {
			Draw_text((char*)pix,XBASE0-2+x*XSIDE ,YBASE0+YSIDE*y,coul, BKGCOLOR ,1, 1,3,MVk[(y*NPLGN)+x+page].norml);
		 }
      }
   }
   
   // draw Shift and Control keys status
   // Shift - position 0,4
   if (SHIFTON==1)
   {
	   Draw_text((char*)pix,XBASE0-2+0*XSIDE ,YBASE0+YSIDE*4,RGB565(2,2,31), BKGCOLOR ,1, 1,3,MVk[(4*NPLGN)+0+page].shift);
   }
   // Control - position 0,3
   if (CTRLON==1)
   {
	   Draw_text((char*)pix,XBASE0-2+0*XSIDE ,YBASE0+YSIDE*3,RGB565(2,2,31), BKGCOLOR ,1, 1,3,MVk[(3*NPLGN)+0+page].ctrl);
   }

   DrawBoxBmp((char*)pix,XBASE3+vx*XSIDE,YBASE3+vy*YSIDE, XSIDE,YSIDE, RGB565(31, 2, 1));
	if (SHIFTON==1)
	{
		Draw_text((char*)pix,XBASE0-2+vx*XSIDE ,YBASE0+YSIDE*vy,RGB565(2,31,1), BKGCOLOR ,1, 1,3,MVk[(vy*NPLGN)+vx+page].shift);
	}
	else if (CTRLON==1)
	{
		Draw_text((char*)pix,XBASE0-2+vx*XSIDE ,YBASE0+YSIDE*vy,RGB565(2,31,1), BKGCOLOR ,1, 1,3,MVk[(vy*NPLGN)+vx+page].ctrl);
	}
	else
	{
		Draw_text((char*)pix,XBASE0-2+vx*XSIDE ,YBASE0+YSIDE*vy,RGB565(2,31,1), BKGCOLOR ,1, 1,3,MVk[(vy*NPLGN)+vx+page].norml);
	}
	if (vx==0 && vy==4 && SHIFTON==1) // diferent Shift color if Shift is ON - position 0,4
	{
		Draw_text((char*)pix,XBASE0-2+vx*XSIDE ,YBASE0+YSIDE*vy,RGB565(2,31,21), BKGCOLOR ,1, 1,3,MVk[(vy*NPLGN)+vx+page].shift);
	}
	if (vx==0 && vy==3 && CTRLON==1) // diferent Conrol color if Control is ON - position 0,3
	{
		Draw_text((char*)pix,XBASE0-2+vx*XSIDE ,YBASE0+YSIDE*vy,RGB565(2,31,21), BKGCOLOR ,1, 1,3,MVk[(vy*NPLGN)+vx+page].ctrl);
	}
	
}

int check_vkey2(int x,int y)
{
   int page;
   //check which key is press
   if (keypad_only())
      return (x < PAD_DIGIT_KEYS) ? pad_keys[x].val : RETROK_r;

   page= (NPAGE==-1) ? 0 : 5*NPLGN;
   return MVk[y*NPLGN+x+page].val;
}

