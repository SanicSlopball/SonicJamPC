#!/usr/bin/env python3
"""Translate a vdp2.comp-style GLSL compute shader into C++ for the shim (see glsl.h)."""
import re,sys
t=open(sys.argv[1]).read()
t=re.sub(r'#version.*\n','',t)
t=re.sub(r'layout\(local_size[^;]*;','',t)
bufs=re.findall(r'layout\(std430, binding = (\d+)\) (?:readonly )?buffer \w+\s*\{ uint d\[\]; \} (\w+);',t)
t=re.sub(r'layout\(std430, binding = \d+\) (?:readonly )?buffer (\w+)\s*\{ uint d\[\]; \} (\w+);',r'struct \1_t{uint*d;} \2;',t)
t=re.sub(r'layout\(rgba8[^;]*;','Image scanout;',t)
t=re.sub(r'\binout\s+(\w+)\s+(\w+)',r'\1& \2',t)
t=re.sub(r'\bout\s+(\w+)\s+(\w+)',r'\1& \2',t)
t=t.replace('void main()','void shader_main()')
t=t.replace('gl_GlobalInvocationID','gid')
# array constructors  T[N]( ... )  ->  { ... }
while True:
    m=re.search(r'\b(?:uint|int|float)\[\d+\]\(',t)
    if not m: break
    i=m.end();d=1
    while d:
        c=t[i]; d+= (c=='(')-(c==')'); i+=1
    t=t[:m.start()]+'{'+t[m.end():i-1]+'}'+t[i:]
t=re.sub(r'\bconst (uint|int|float) (\w+)\[(\d+)\]\s*=\s*\{',r'const \1 \2[\3]={',t)
t=t.replace('floor(','floor(')
print('#include "glsl.h"\nuvec3g gid;\n'+t)
print('void set_buf(int b,uint*p){switch(b){'+''.join('case %s:%s.d=p;break;'%(b,n) for b,n in bufs)+'}}')
print('void set_img(uint32_t*img,int w){'+('scanout.px=img;scanout.w=w;' if 'Image scanout' in t else '')+'}')
print('void run_pixel(int x,int y){gid.x=x;gid.y=y;gid.xy=uvec2((uint)x,(uint)y);shader_main();}')
