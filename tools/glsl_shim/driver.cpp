// Runs the translated vdp2.comp over a saved state and compares against the software compositor.
extern "C" {
#include "saturn.h"
}
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstdint>
#include <cstring>
void set_buf(int,unsigned*);void set_img(uint32_t*,int);
void run_pixel(int x,int y);
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"usage: driver state out_gpu.png out_cpu.png [wide=1] [steps]\n");return 2;}
  saturn*s=(saturn*)malloc(sizeof*s);FILE*f=fopen(argv[1],"rb");if(!f||fread(s,1,sizeof*s,f)!=sizeof*s){fprintf(stderr,"bad state\n");return 1;}fclose(f);
  int wide=argc>4?atoi(argv[4]):1; if(wide)ws_note_list_dma(s);ws_poll(s);
  if(argc>5){FILE*o=fopen(argv[5],"rb");if(o){fread(s->vdp1_fb[s->fb_draw^1],1,VDP1_FB_SZ,o);fclose(o);memset(s->vdp1_meshfb[s->fb_draw^1],0,VDP1_FB_SZ);}}
  int w,h;vdp2_display_size(s,&w,&h);
  s->layer_lock=1;s->layer_mask=0x3f;
  std::vector<uint32_t> cpu((size_t)w*h),gpu((size_t)w*h,0);
  vdp2_render(s,cpu.data(),w,h,1);
  std::vector<unsigned> v2(VDP2_VRAM_SZ/4),cr(CRAM_SIZE/4),rg(800,0),fb(2*512*256),mesh(2*512*256);
  memcpy(v2.data(),s->vdp2_vram,VDP2_VRAM_SZ);memcpy(cr.data(),s->cram,CRAM_SIZE);
  for(int i=0;i<256;i++)rg[i]=s->vdp2_reg[i];
  for(int b=0;b<2;b++)for(int i=0;i<512*256;i++){fb[b*512*256+i]=(s->vdp1_fb[b][i*2]<<8)|s->vdp1_fb[b][i*2+1];mesh[b*512*256+i]=(s->vdp1_meshfb[b][i*2]<<8)|s->vdp1_meshfb[b][i*2+1];}
  rg[256]=w;rg[257]=h;rg[258]=s->fb_draw^1;rg[260]=0x3f;rg[269]=1;rg[270]=1;
  rg[784]=s->vdp1_fb8[s->fb_draw^1];rg[785]=(g_ws_active&&w>320)?(w-320)/2:0;
  set_buf(1,v2.data());set_buf(2,cr.data());set_buf(3,rg.data());set_buf(5,fb.data());set_buf(6,mesh.data());set_img(gpu.data(),w);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)run_pixel(x,y);
  long diff=0,big=0;for(size_t i=0;i<gpu.size();i++){uint32_t a=gpu[i],b=cpu[i];int d=0;for(int k=0;k<3;k++){int da=abs((int)((a>>(8*k))&255)-(int)((b>>(8*k))&255));if(da>d)d=da;}if(d>2)diff++;if(d>24)big++;}
  printf("%dx%d pixels differing >2: %ld (%.2f%%), >24: %ld (%.2f%%)\n",w,h,diff,100.0*diff/gpu.size(),big,100.0*big/gpu.size());
  png_write(argv[2],gpu.data(),w,h);png_write(argv[3],cpu.data(),w,h);return 0;}
