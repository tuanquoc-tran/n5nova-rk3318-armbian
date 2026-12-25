// fd65x-probe: tim chan GPIO (CLK/DAT) cua chip man hinh FD650/FD6551/TM1650 tren box H616/H618.
// Thu moi cap (clk,dat) trong cac bank PH/PI chua bi kernel dung; cap nao ACK thi bat sang "8888" 3 giay.
// Chay: sudo ./fd65x-probe            (quet PG10-19, PH2-10, PI0-16, PL2-10; khong dong vao eMMC/the SD/WiFi/UART/PMIC)
//       sudo ./fd65x-probe 261 266    (chi thu 1 cap: clk=261 dat=266)
#define _GNU_SOURCE
#include <linux/gpio.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>
#include <errno.h>

static int chipfd=-1, fscl=-1, fsda=-1;
#define IN_PU (GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_BIAS_PULL_UP)
#define IN_PD (GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_BIAS_PULL_DOWN)
#define OUT   (GPIO_V2_LINE_FLAG_OUTPUT)
static int req_line(unsigned off, unsigned long long flags, int val){
  struct gpio_v2_line_request r; memset(&r,0,sizeof r);
  r.offsets[0]=off; r.num_lines=1; snprintf(r.consumer,sizeof r.consumer,"fd65x-probe");
  r.config.flags=flags;
  if(flags&OUT){ r.config.num_attrs=1; r.config.attrs[0].attr.id=GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
    r.config.attrs[0].attr.values=val?1:0; r.config.attrs[0].mask=1; }
  if(ioctl(chipfd,GPIO_V2_GET_LINE_IOCTL,&r)<0) return -1;
  return r.fd;
}
static void set_cfg(int fd, unsigned long long flags, int val){
  struct gpio_v2_line_config c; memset(&c,0,sizeof c); c.flags=flags;
  if(flags&OUT){ c.num_attrs=1; c.attrs[0].attr.id=GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
    c.attrs[0].attr.values=val?1:0; c.attrs[0].mask=1; }
  ioctl(fd,GPIO_V2_LINE_SET_CONFIG_IOCTL,&c);
}
static int rd(int fd){ struct gpio_v2_line_values v; v.mask=1; v.bits=0;
  if(ioctl(fd,GPIO_V2_LINE_GET_VALUES_IOCTL,&v)<0) return -1; return (int)(v.bits&1); }
static void wrv(int fd,int val){ struct gpio_v2_line_values v; v.mask=1; v.bits=val?1:0;
  ioctl(fd,GPIO_V2_LINE_SET_VALUES_IOCTL,&v); }
static void dly(void){ usleep(8); }
static void SDA(int v){ if(v) set_cfg(fsda,IN_PU,0); else set_cfg(fsda,OUT,0); dly(); }
static void SCL(int v){ wrv(fscl,v); dly(); }
static void bstart(void){ SDA(1); SCL(1); SDA(0); SCL(0); }
static void bstop(void){ SDA(0); SCL(1); SDA(1); dly(); }
static int bwr(uint8_t b){ for(int i=7;i>=0;i--){ SDA((b>>i)&1); SCL(1); SCL(0);} 
  set_cfg(fsda,IN_PU,0); dly(); SCL(1); int ack=(rd(fsda)==0); SCL(0); return ack; }
static int cmd2(uint8_t a,uint8_t d){ bstart(); int k1=bwr(a); int k2=bwr(d); bstop(); return k1&&k2; }
static int open_chip(const char *label){
  DIR *d=opendir("/dev"); struct dirent *e; int fd=-1; if(!d) return -1;
  while((e=readdir(d))){ if(strncmp(e->d_name,"gpiochip",8)) continue;
    char p[128]; snprintf(p,sizeof p,"/dev/%s",e->d_name); int t=open(p,O_RDWR); if(t<0) continue;
    struct gpiochip_info gi; memset(&gi,0,sizeof gi);
    if(ioctl(t,GPIO_GET_CHIPINFO_IOCTL,&gi)==0 && !strcmp(gi.label,label)){ fd=t; break; } close(t); }
  closedir(d); return fd;
}
static const char *name(unsigned o, char *b){ sprintf(b,"P%c%u(%u)",'A'+o/32,o%32,o); return b; }

/* tra ve 1 neu cap (c,s) ACK */
static int try_pair(unsigned c, unsigned s, int light){
  fscl=req_line(c,OUT,1); if(fscl<0) return -1;
  fsda=req_line(s,IN_PU,0); if(fsda<0){ close(fscl); return -1; }
  int ok=0;
  /* SDA phai doc 1 khi tha (pull-up) va doc 0 khi keo xuong -> khong bi dinh muc */
  if(rd(fsda)==1){
    set_cfg(fsda,OUT,0); dly(); set_cfg(fsda,IN_PD,0); usleep(50); int lowok=1; (void)lowok;
    set_cfg(fsda,IN_PU,0); usleep(50);
    if(rd(fsda)==1 && cmd2(0x48,0x01) && cmd2(0x68,0xff)) ok=1;
    if(ok && light){ static const uint8_t a[4]={0x68,0x6a,0x6c,0x6e};
      cmd2(0x48,0x71); for(int i=0;i<4;i++) cmd2(a[i],0xff); sleep(3);
      for(int i=0;i<4;i++) cmd2(a[i],0x00); cmd2(0x48,0x00); }
  }
  /* tra chan ve input pull-up */
  set_cfg(fscl,IN_PU,0); set_cfg(fsda,IN_PU,0);
  close(fscl); close(fsda); return ok;
}


struct cand { const char *chip; unsigned off; char nm[12]; int cls; };
/* cls: 1 = keo len ngoai (doc 1 ca khi pull-down), 2 = tha noi, 0 = keo xuong / khong dung */
static int classify(unsigned off){
  int fd=req_line(off,IN_PD,0); if(fd<0) return -1;
  usleep(200); int a=rd(fd); close(fd);
  fd=req_line(off,IN_PU,0); if(fd<0) return -1;
  usleep(200); int b=rd(fd); close(fd);
  if(a==1&&b==1) return 1; if(a==0&&b==1) return 2; return 0;
}
static int scan_chip(const char *label, const char *banks, int light){
  chipfd=open_chip(label); if(chipfd<0){ printf("(khong co %s)\n",label); return 0; }
  struct cand c[200]; int n=0, busy=0;
  /* banks: chuoi cac cap "<chu><so_chan_max>" */
  for(const char *p=banks;*p;){ char bk=*p++; int mx=strtol(p,(char**)&p,10); if(*p==',') p++;
    unsigned base = (strcmp(label,"7022000.pinctrl")==0) ? (unsigned)(bk-'L')*32 : (unsigned)(bk-'A')*32;
    for(int i=0;i<=mx;i++){ unsigned off=base+i;
      /* bo qua chan nguy hiem: PH0/PH1 UART0, PG0-9 SDIO WiFi + UART1, PL0/PL1 I2C toi PMIC */
      if((bk=='H'&&i<=1)||(bk=='G'&&i<=9)||(bk=='L'&&i<=1)) continue;
      int k=classify(off);
      if(k<0){ busy++; continue; }
      c[n].chip=label; c[n].off=off; sprintf(c[n].nm,"P%c%d",bk,i); c[n].cls=k; n++; } }
  printf("[%s] chan trong: %d, dang bi kernel dung: %d\n",label,n,busy);
  printf("  Keo len ngoai (ung vien tot):"); for(int i=0;i<n;i++) if(c[i].cls==1) printf(" %s(%u)",c[i].nm,c[i].off); printf("\n");
  printf("  Tha noi:"); for(int i=0;i<n;i++) if(c[i].cls==2) printf(" %s(%u)",c[i].nm,c[i].off); printf("\n");
  int found=0; char b1[24],b2[24];
  for(int i=0;i<n;i++) for(int j=0;j<n;j++){ if(i==j||c[i].cls==0||c[j].cls==0) continue;
    int r=try_pair(c[i].off,c[j].off,0);
    if(r>0){ int sw=try_pair(c[j].off,c[i].off,0);
      printf("  ACK: clk=%s(%u) dat=%s(%u)  (dao nguoc: %s)\n",c[i].nm,c[i].off,c[j].nm,c[j].off, sw>0?"cung ACK":"khong ACK");
      found++; } }
  (void)b1;(void)b2; close(chipfd); return found;
}

/* FD6551 khong tra ACK -> che do "nhin": gui lenh bat het doan LED, nguoi dung nhin man hinh */
static void light_all(void){
  static const uint8_t ctl[4]={0x01,0x11,0x71,0x0F};
  static const uint8_t a[5]={0x66,0x68,0x6a,0x6c,0x6e};
  for(int k=0;k<4;k++){ cmd2(0x48,ctl[k]); for(int i=0;i<5;i++) cmd2(a[i],0xff); usleep(120000); }
}
static void clear_all(void){ static const uint8_t a[5]={0x66,0x68,0x6a,0x6c,0x6e};
  for(int i=0;i<5;i++) cmd2(a[i],0x00); cmd2(0x48,0x00); }
static int hold_ms=2000;
static int visual(int n, unsigned *l){
  chipfd=open_chip("300b000.pinctrl"); if(chipfd<0){ fprintf(stderr,"sudo?\n"); return 1; }
  int step=0;
  for(int i=0;i<n;i++) for(int j=0;j<n;j++){ if(i==j) continue;
    fscl=req_line(l[i],OUT,1); fsda=req_line(l[j],IN_PU,0);
    if(fscl<0||fsda<0){ if(fscl>=0) close(fscl); if(fsda>=0) close(fsda); printf("  clk=%u dat=%u: chan dang bi dung, bo qua\n",l[i],l[j]); continue; }
    step++; printf("[%d] clk=%u dat=%u\n",step,l[i],l[j]); fflush(stdout);
    light_all(); usleep(hold_ms*1000); clear_all();
    set_cfg(fscl,IN_PU,0); set_cfg(fsda,IN_PU,0); close(fscl); close(fsda); usleep(300000);
  }
  printf("Xong. Cap nao lam man hinh sang thi ghi lai so [..] do.\n"); return 0;
}

/* --giu <pin>: giu chan o muc 0 roi 1, moi muc 3 giay (xem chan co noi thang vao den khong) */
static int hold_pin(unsigned p){
  chipfd=open_chip("300b000.pinctrl"); if(chipfd<0) return 1;
  int fd=req_line(p,OUT,0); if(fd<0){ printf("chan %u dang bi dung\n",p); return 1; }
  printf("chan %u = 0 (3 giay)\n",p); fflush(stdout); sleep(3);
  wrv(fd,1); printf("chan %u = 1 (3 giay)\n",p); fflush(stdout); sleep(3);
  set_cfg(fd,IN_PU,0); close(fd); return 0;
}
/* --fd6551 <clk> <dat>: thu lan luot cac lenh/dia chi, moi buoc 2.5 giay */
static void cl(void){ for(int a=0x60;a<=0x7e;a+=2) cmd2(a,0); }
static void step(const char *m){ static int k=0; printf("[buoc %d] %s\n",++k,m); fflush(stdout); usleep(2500000); }
static int explore(unsigned c, unsigned d){
  chipfd=open_chip("300b000.pinctrl"); if(chipfd<0) return 1;
  fscl=req_line(c,OUT,1); fsda=req_line(d,IN_PU,0); if(fscl<0||fsda<0){ printf("chan bi dung\n"); return 1; }
  char m[96];
  cl(); cmd2(0x48,0x00); step("tat het (moc so sanh)");
  static const uint8_t ctl[]={0x01,0x0f,0x11,0x31,0x71,0x09,0x05,0xff};
  for(unsigned i=0;i<sizeof ctl;i++){ cmd2(0x48,ctl[i]); for(int a=0x66;a<=0x6e;a+=2) cmd2(a,0xff);
    snprintf(m,sizeof m,"lenh dieu khien 0x48=0x%02x + o so 0x66..0x6e = 0xff",ctl[i]); step(m); }
  cmd2(0x48,0x0f);
  for(int a=0x60;a<=0x7e;a+=2){ cl(); cmd2(a,0xff); snprintf(m,sizeof m,"chi dia chi 0x%02x = 0xff",a); step(m); }
  cl(); cmd2(0x48,0x00); set_cfg(fscl,IN_PU,0); set_cfg(fsda,IN_PU,0); printf("Xong.\n"); return 0;
}
int main(int argc,char **argv){
  char b1[24],b2[24];
  if(argc==3 && !strcmp(argv[1],"--giu")) return hold_pin(strtoul(argv[2],0,0));
  if(argc==4 && !strcmp(argv[1],"--fd6551")) return explore(strtoul(argv[2],0,0),strtoul(argv[3],0,0));
  if(argc>=2 && !strcmp(argv[1],"--nhin")){ unsigned l[40]; int n=0;
    int st=2; if(argc>2 && !strcmp(argv[2],"--nhanh")){ hold_ms=500; st=3; }
    if(argc==st){ l[n++]=229; l[n++]=230; l[n++]=231; }   /* PH5 PH6 PH7: chan co keo len ngoai */
    else for(int i=st;i<argc&&n<40;i++) l[n++]=strtoul(argv[i],0,0);
    return visual(n,l); }
  if(argc>=3){ const char *lab = argc>=4 ? argv[3] : "300b000.pinctrl";
    chipfd=open_chip(lab); if(chipfd<0){ fprintf(stderr,"khong mo duoc %s (sudo?)\n",lab); return 1; }
    unsigned cl=strtoul(argv[1],0,0), s=strtoul(argv[2],0,0);
    int r=try_pair(cl,s,1); printf("clk=%u dat=%u -> %s\n",cl,s, r>0?"ACK (man hinh co sang 8888 trong 3 giay khong?)":r<0?"chan dang bi kernel dung":"khong ACK"); (void)b1;(void)b2; return 0; }
  printf("Buoc 1: doc muc chan (chi doc), Buoc 2: thu cap chan...\n"); fflush(stdout);
  int f=0;
  f+=scan_chip("300b000.pinctrl","G19,H10,I16",0);
  f+=scan_chip("7022000.pinctrl","L10",0);
  if(!f) printf("Khong tim thay cap nao ACK.\n"); else printf("\nThu tung cap: sudo ./fd65x-probe <clk> <dat> [7022000.pinctrl neu la chan PL]\n");
  return 0;
}
