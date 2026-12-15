// Replays the VDP1 command list of a saved state twice: once on the CPU rasteriser, once as an op
// stream through the translated vdp1.comp, and compares the resulting framebuffers.
extern "C" {
#include "saturn.h"
#include "vulkan_renderer.h"
}
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
void set_buf(int,unsigned*);void set_img(uint32_t*,int);void run_pixel(int,int);
static std::vector<saturn_vk_vdp1_op> g_ops;
static int enq(void*,const saturn_vk_vdp1_op*o){g_ops.push_back(*o);return 1;}
static void rst(void*){}
static void walk(saturn*s){vdp1_begin_frame(s);for(int i=0;i<2000000&&!s->vdp1_cef;i++)vdp1_tick(s,1u<<20);}
int main(int argc,char**argv){
  saturn*s=(saturn*)malloc(sizeof*s);FILE*f=fopen(argv[1],"rb");if(!f||fread(s,1,sizeof*s,f)!=sizeof*s){fprintf(stderr,"bad state\n");return 1;}fclose(f);
  int wide=argc>2?atoi(argv[2]):0;if(wide)ws_note_list_dma(s);
  unsigned b=s->fb_draw;
  memset(s->vdp1_fb[b],0,VDP1_FB_SZ);memset(s->vdp1_meshfb[b],0,VDP1_FB_SZ);
  walk(s);
  std::vector<uint8_t> cpu(s->vdp1_fb[b],s->vdp1_fb[b]+VDP1_FB_SZ);
  memset(s->vdp1_fb[b],0,VDP1_FB_SZ);memset(s->vdp1_meshfb[b],0,VDP1_FB_SZ);
  saturn_vdp1_gpu_sink sink={0,enq,rst};vdp1_gpu_bind(s,&sink);
  walk(s);
  printf("fb8=%d ops=%zu\n",s->vdp1_reg[0]&1,g_ops.size());
  size_t n=g_ops.size();
  std::vector<unsigned> v1(0x80000/4),rg(800,0),ops(n*25+1),fb(2*512*256,0),mesh(2*512*256,0),th(512*2),tr;
  memcpy(v1.data(),s->vdp1_vram,VDP1_VRAM_SZ<0x80000?VDP1_VRAM_SZ:0x80000);
  memcpy(ops.data(),g_ops.data(),n*sizeof(saturn_vk_vdp1_op));
  for(int t=0;t<512;t++){th[t*2]=tr.size();th[t*2+1]=n;for(size_t i=0;i<n;i++)tr.push_back(i);}
  rg[270]=1;
  set_buf(0,v1.data());set_buf(3,rg.data());set_buf(4,ops.data());set_buf(5,fb.data());set_buf(6,mesh.data());set_buf(8,th.data());set_buf(9,tr.data());
  for(int y=0;y<256;y++)for(int x=0;x<512;x++)run_pixel(x,y);
  long bad=0,tot=0,nz=0;for(int i=0;i<512*256;i++){unsigned c=(cpu[i*2]<<8)|cpu[i*2+1],g=fb[b*512*256+i];if(c||g){tot++;if(c!=g)bad++;}if(c)nz++;}
  {int shown=0;for(int i=0;i<512*256&&shown<12;i++){unsigned c=(cpu[i*2]<<8)|cpu[i*2+1],g=fb[b*512*256+i];if(c!=g){printf("slot x=%d y=%d cpu=%04x gpu=%04x\n",i%512,i/512,c,g);shown++;}}}
  for(size_t i=0;i<n&&i<14;i++)printf("op%zu kind=%u pm=%04x chr=%x tw=%u th=%u xy=%d,%d %d,%d %d,%d %d,%d sys=%d,%d flip=%08x\n",i,g_ops[i].kind,g_ops[i].pmod,g_ops[i].chr,g_ops[i].tw,g_ops[i].th,g_ops[i].xy[0],g_ops[i].xy[1],g_ops[i].xy[2],g_ops[i].xy[3],g_ops[i].xy[4],g_ops[i].xy[5],g_ops[i].xy[6],g_ops[i].xy[7],g_ops[i].sys_x1,g_ops[i].sys_y1,g_ops[i].flip);
  for(int y=177;y<181;y++){for(int pass=0;pass<2;pass++){printf("%s y=%d: ",pass?"gpu":"cpu",y);for(int x=130;x<146;x++){unsigned c=(cpu[(y*512+x)*2]<<8)|cpu[(y*512+x)*2+1],g=fb[b*512*256+y*512+x];printf("%04x ",pass?g:c);}printf("\n");}}
  for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){long m=0,tt=0;for(int y=170;y<215;y++)for(int x=80;x<250;x++){int yy=y+dy,xx=x+dx;unsigned c=(cpu[(y*512+x)*2]<<8)|cpu[(y*512+x)*2+1],g=fb[b*512*256+yy*512+xx];if(c||g){tt++;if(c==g)m++;}}printf("shift dy=%d dx=%d match %ld/%ld\n",dy,dx,m,tt);}
  printf("nonzero cpu %ld, union %ld, mismatching %ld (%.2f%%)\n",nz,tot,bad,tot?100.0*bad/tot:0);
  if(argc>3){FILE*o=fopen(argv[3],"wb");for(int i=0;i<512*256;i++){unsigned g=fb[b*512*256+i];fputc(g>>8,o);fputc(g&255,o);}fclose(o);}
  return 0;}
