#ifndef VKBD_H
#define VKBD_H 1

/* Size of the keyboard shown for the current machine */
int vkbd_columns(void);
int vkbd_rows(void);
void virtual_kdb(char *pixels,int vx,int vy);
int check_vkey2(int x,int y);

#endif
