#include "gl_platform.h"
#include "gpu_renderer.h"
#include <assert.h>

#define W 64
#define H 64
typedef struct { Edge data[3]; Edge *edges[3]; int indices[3]; Face face; Face *faces[1]; Obj obj; } Triangle;
static void triangle(Triangle *t, Point *p, Color color) {
    for(int i=0;i<3;i++){t->data[i]=(Edge){p[i],p[(i+1)%3]};t->edges[i]=&t->data[i];t->indices[i]=i;}
    t->face=(Face){t->indices,3,color};t->faces[0]=&t->face;
    t->obj=(Obj){t->edges,3,t->faces,1};
}
static Point at(float x,float y,float z){return (Point){(x-W/2)*z/f,-(y-H/2)*z/f,z};}
static void readFrame(Color *out){
    Color raw[W*H];glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,raw);
    for(int y=0;y<H;y++)memcpy(out+y*W,raw+(H-1-y)*W,W*sizeof(Color));
}
int main(void){
    assert(glfwInit());
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,2);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GLFW_TRUE);
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER,GLFW_FALSE);
    glfwWindowHint(GLFW_DEPTH_BITS,24);
    GLFWwindow *window=glfwCreateWindow(W,H,"GPU tests",NULL,NULL);assert(window);
    glfwMakeContextCurrent(window);
#ifdef _WIN32
    assert(gladLoadGL((GLADloadfunc)glfwGetProcAddress));
#endif
    glViewport(0,0,W,H);
    printf("Test renderer: %s\n",glGetString(GL_RENDERER));
    cameraPos=(Point){0,0,0};f=32;
    Point p[]={at(8,8,1),at(56,8,8),at(32,56,8)};
    Point q[]={at(8,8,3),at(56,8,3),at(32,56,3)};
    Triangle a,b;triangle(&a,p,(Color){255,0,0,255});triangle(&b,q,(Color){0,0,255,255});
    Obj *objects[]={&a.obj,&b.obj};Scene scene={.objects=objects,.objCount=2};
    Color cpu[W*H],overlay[W*H],gpu[W*H],reverse[W*H];
    drawFrame(&scene,cpu,W,H);
    assert(initGpuRenderer());
    drawFrame(&scene,overlay,W,H);readFrame(gpu);
    for(int i=0;i<W*H;i++)assert(overlay[i].a==0);
    assert(gpu[16*W+16].r==255 && gpu[16*W+48].b==255);
    // Check the GPU and CPU agree away from triangle edges / depth ties.
    int differences=0;
    for(int i=0;i<W*H;i++)if(memcmp(&gpu[i],&cpu[i],3))differences++;
    assert(differences<20);
    objects[0]=&b.obj;objects[1]=&a.obj;
    drawFrame(&scene,overlay,W,H);readFrame(reverse);
    assert(!memcmp(gpu,reverse,sizeof(gpu)));
    // UI sits above the 3D scene, row zero is the top, and untouched pixels stay transparent.
    overlay[0]=(Color){0,255,0,255};
    overlay[16*W+16]=(Color){0,255,0,255};
    drawGpuOverlay(overlay,W,H);readFrame(reverse);
    assert(reverse[0].g==255 && reverse[0].r==0);
    assert(reverse[16*W+16].g==255 && reverse[16*W+16].r==0);
    assert(reverse[16*W+48].b==255);
    // Near-plane clipping and behind-camera rejection.
    Point crossing[]={{-.5f,-.5f,1},{.5f,-.5f,1},{0,.5f,-.5f}};
    triangle(&a,crossing,(Color){255,0,0,255});objects[0]=&a.obj;scene.objCount=1;
    drawFrame(&scene,overlay,W,H);readFrame(gpu);
    int lit=0;for(int i=0;i<W*H;i++)lit+=gpu[i].r==255 && gpu[i].g==0;assert(lit>0);
    for(int i=0;i<3;i++)crossing[i].z=-1;
    triangle(&a,crossing,(Color){255,0,0,255});
    drawFrame(&scene,overlay,W,H);readFrame(gpu);
    for(int i=0;i<W*H;i++)assert(gpu[i].r==skyColor.r && gpu[i].g==skyColor.g);
    drawGpuOverlay(overlay,W,H);
    assert(!gpuRendererHasError());
    shutdownGpuRenderer();
    drawFrame(&scene,cpu,W,H);assert(cpu[0].r==skyColor.r);
    glfwDestroyWindow(window);glfwTerminate();
    puts("GPU depth order, CPU parity, clipping, overlay placement and cleanup passed.");
}
