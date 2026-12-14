#define _GNU_SOURCE
#include <jni.h>
#include <dlfcn.h>
#include <link.h>
#include <pthread.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "orca/mobile/slicing_sdk_c.h"

/* C only: no DT_NEEDED SDK and no shared C++ runtime. All pointers come from one checked handle. */
#define JNI_METHOD(name) Java_com_honor_forge_mobile_producerqa23e_NativeApi_##name
#define MAX_JSON (16u * 1024u * 1024u)
static pthread_mutex_t guard=PTHREAD_MUTEX_INITIALIZER;
static void *library;
static orca_mobile_slicing_context *active;
static const char *(*api_version)(void);
static const char *(*api_capabilities)(void);
static orca_mobile_slicing_context *(*api_create)(const char *);
static int (*api_execute)(orca_mobile_slicing_context *,const char *,orca_mobile_slicing_event_fn,void *,char **);
static void (*api_cancel)(orca_mobile_slicing_context *);
static void (*api_destroy)(orca_mobile_slicing_context *);
static void (*api_free)(char *);

static void fail(JNIEnv *e,const char *msg){jclass c=(*e)->FindClass(e,"java/lang/IllegalStateException");if(c){(*e)->ThrowNew(e,c,msg);(*e)->DeleteLocalRef(e,c);}}
static jbyteArray bytes(JNIEnv *e,const char *s,size_t n){if(n>MAX_JSON){fail(e,"NATIVE_RESULT_LIMIT");return NULL;}jbyteArray a=(*e)->NewByteArray(e,(jsize)n);if(a&&n)(*e)->SetByteArrayRegion(e,a,0,(jsize)n,(const jbyte *)s);return a;}
static char *input(JNIEnv *e,jbyteArray a,size_t max){if(!a){fail(e,"NULL_BYTES");return NULL;}jsize n=(*e)->GetArrayLength(e,a);if(n<=0||(size_t)n>max){fail(e,"INPUT_LIMIT");return NULL;}char *s=malloc((size_t)n+1);if(!s){fail(e,"ALLOC");return NULL;}(*e)->GetByteArrayRegion(e,a,0,n,(jbyte *)s);if((*e)->ExceptionCheck(e)){free(s);return NULL;}if(memchr(s,0,(size_t)n)){free(s);fail(e,"EMBEDDED_NUL");return NULL;}s[n]=0;return s;}
static int valid_handle(JNIEnv *e,jlong h){if(!library||!active||(uintptr_t)active!=(uint64_t)h){fail(e,"SHIM_HANDLE_MISMATCH");return 0;}return 1;}

JNIEXPORT jbyteArray JNICALL JNI_METHOD(load)(JNIEnv *e,jclass ignored,jbyteArray path){
    (void)ignored;char *p=input(e,path,PATH_MAX-1);if(!p)return NULL;
    pthread_mutex_lock(&guard);jbyteArray result=NULL;void *candidate=NULL;char canonical[PATH_MAX];
    if(library){fail(e,"SHIM_ALREADY_LOADED");goto done;}
    if(p[0]!='/'||!realpath(p,canonical)||strcmp(p,canonical)){fail(e,"SDK_PATH_NOT_CANONICAL");goto done;}
    for(const char *c=p;*c;c++)if((unsigned char)*c<32||*c=='"'||*c=='\\'){fail(e,"SDK_PATH_ENCODING");goto done;}
    struct stat st;if(lstat(p,&st)||!S_ISREG(st.st_mode)||access(p,W_OK)==0){fail(e,"SDK_FILE_NOT_READONLY_REGULAR");goto done;}
    candidate=dlopen(p,RTLD_NOW|RTLD_LOCAL);if(!candidate){fail(e,dlerror());goto done;}
    const char *names[]={"orca_mobile_slicing_version","orca_mobile_slicing_capabilities","orca_mobile_slicing_create","orca_mobile_slicing_execute","orca_mobile_slicing_cancel","orca_mobile_slicing_destroy","orca_mobile_slicing_free_string"};
    void *symbols[7],*base=NULL;char evidence[32768];size_t used=0;
    used+=(size_t)snprintf(evidence+used,sizeof(evidence)-used,"{\"symbols\":[");
    for(size_t i=0;i<7;i++){
        dlerror();symbols[i]=dlsym(candidate,names[i]);const char *error=dlerror();Dl_info loc;char resolved[PATH_MAX];
        if(error||!symbols[i]||!dladdr(symbols[i],&loc)||!loc.dli_fname||!realpath(loc.dli_fname,resolved)||strcmp(resolved,p)||(base&&base!=loc.dli_fbase)){fail(e,"SDK_SYMBOL_ADDRESS_MISMATCH");goto done;}
        base=loc.dli_fbase;int n=snprintf(evidence+used,sizeof(evidence)-used,"%s{\"name\":\"%s\",\"path\":\"%s\",\"base\":\"%p\"}",i?",":"",names[i],p,base);
        if(n<0||(size_t)n>=sizeof(evidence)-used){fail(e,"LOADER_EVIDENCE_LIMIT");goto done;}used+=(size_t)n;
    }
    if(used+3>=sizeof(evidence)){fail(e,"LOADER_EVIDENCE_LIMIT");goto done;}memcpy(evidence+used,"]}",3);used+=2;
    _Static_assert(sizeof(api_version)==sizeof(void *),"Android function pointer size");
    memcpy(&api_version,&symbols[0],sizeof(api_version));memcpy(&api_capabilities,&symbols[1],sizeof(api_capabilities));memcpy(&api_create,&symbols[2],sizeof(api_create));memcpy(&api_execute,&symbols[3],sizeof(api_execute));memcpy(&api_cancel,&symbols[4],sizeof(api_cancel));memcpy(&api_destroy,&symbols[5],sizeof(api_destroy));memcpy(&api_free,&symbols[6],sizeof(api_free));
    result=bytes(e,evidence,used);if(!result||(*e)->ExceptionCheck(e))goto done;
    library=candidate;candidate=NULL;
done:if(candidate)dlclose(candidate);pthread_mutex_unlock(&guard);free(p);return result;
}

struct phdr_text {char *p;size_t used,cap;int overflow;};
static int phdr_visit(struct dl_phdr_info *info,size_t size,void *data){(void)size;struct phdr_text *b=data;int n=snprintf(b->p+b->used,b->cap-b->used,"%p %s\n",(void *)info->dlpi_addr,info->dlpi_name?info->dlpi_name:"");if(n<0||(size_t)n>=b->cap-b->used){b->overflow=1;return 1;}b->used+=(size_t)n;return 0;}
JNIEXPORT jbyteArray JNICALL JNI_METHOD(info)(JNIEnv *e,jclass ignored,jint which){
    (void)ignored;pthread_mutex_lock(&guard);jbyteArray out=NULL;
    if(!library){fail(e,"SDK_NOT_LOADED");goto done;}
    if(which==0||which==1){const char *s=which==0?api_version():api_capabilities();if(!s){fail(e,"NULL_STATIC_RESULT");goto done;}size_t n=strnlen(s,MAX_JSON+1u);out=bytes(e,s,n);}
    else if(which==2){FILE *f=fopen("/proc/self/maps","rb");if(!f){fail(e,"SELF_MAPS_UNAVAILABLE");goto done;}size_t cap=2u*1024u*1024u;char *b=malloc(cap+1);if(!b){fclose(f);fail(e,"ALLOC");goto done;}size_t n=fread(b,1,cap+1,f);int error=ferror(f);fclose(f);if(error||n>cap)fail(e,"SELF_MAPS_LIMIT");else out=bytes(e,b,n);free(b);}
    else if(which==3){struct phdr_text b={.p=malloc(262144),.used=0,.cap=262144,.overflow=0};if(!b.p){fail(e,"ALLOC");goto done;}dl_iterate_phdr(phdr_visit,&b);if(b.overflow)fail(e,"PHDR_LIMIT");else out=bytes(e,b.p,b.used);free(b.p);}
    else fail(e,"INFO_SELECTOR");
done:pthread_mutex_unlock(&guard);return out;
}
JNIEXPORT jlong JNICALL JNI_METHOD(create)(JNIEnv *e,jclass ignored,jbyteArray workspace){
    (void)ignored;char *p=input(e,workspace,PATH_MAX-1);if(!p)return 0;pthread_mutex_lock(&guard);jlong h=0;
    if(!library||active)fail(e,"SHIM_CREATE_STATE");else{active=api_create(p);if(!active)fail(e,"SDK_CREATE_FAILED");else h=(jlong)(uintptr_t)active;}
    pthread_mutex_unlock(&guard);free(p);return h;
}
JNIEXPORT jobjectArray JNICALL JNI_METHOD(execute)(JNIEnv *e,jclass ignored,jlong h,jbyteArray request){
    (void)ignored;char *s=input(e,request,MAX_JSON);if(!s)return NULL;pthread_mutex_lock(&guard);jobjectArray result=NULL;char *response=NULL;
    if(!valid_handle(e,h))goto done;
    int rc=api_execute(active,s,NULL,NULL,&response);if(!response){fail(e,"SDK_NULL_RESULT");goto done;}
    size_t n=strnlen(response,MAX_JSON+1u);if(n>MAX_JSON){fail(e,"NATIVE_RESULT_LIMIT");goto done;}
    jclass byte_array=(*e)->FindClass(e,"[B");if(!byte_array)goto done;result=(*e)->NewObjectArray(e,2,byte_array,NULL);(*e)->DeleteLocalRef(e,byte_array);if(!result)goto done;
    unsigned char code[4]={(unsigned char)rc,(unsigned char)((uint32_t)rc>>8),(unsigned char)((uint32_t)rc>>16),(unsigned char)((uint32_t)rc>>24)};
    jbyteArray code_array=bytes(e,(const char *)code,4);if(!code_array)goto done;(*e)->SetObjectArrayElement(e,result,0,code_array);(*e)->DeleteLocalRef(e,code_array);if((*e)->ExceptionCheck(e))goto done;
    jbyteArray json=bytes(e,response,n);if(!json)goto done;(*e)->SetObjectArrayElement(e,result,1,json);(*e)->DeleteLocalRef(e,json);
done:if(response)api_free(response);pthread_mutex_unlock(&guard);free(s);return result;
}
JNIEXPORT void JNICALL JNI_METHOD(cancel)(JNIEnv *e,jclass ignored,jlong h){(void)ignored;pthread_mutex_lock(&guard);if(valid_handle(e,h))api_cancel(active);pthread_mutex_unlock(&guard);}
JNIEXPORT void JNICALL JNI_METHOD(destroy)(JNIEnv *e,jclass ignored,jlong h){(void)ignored;pthread_mutex_lock(&guard);if(valid_handle(e,h)){api_destroy(active);active=NULL;}pthread_mutex_unlock(&guard);}
