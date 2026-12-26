# builds an NDK-like sysroot for one ABI from the AOSP sources: headers, link stubs from the *.map.txt lists, crt objects
import os,re,shutil,subprocess,sys
ABI=sys.argv[1]; API=int(sys.argv[2])
A='/opt/build/aosp'; T={'arm64':'aarch64-linux-android','arm':'arm-linux-androideabi'}[ABI]
R=f'/opt/build/tc/{ABI}'; inc=R+'/include'; lib=R+'/lib'
shutil.rmtree(R,ignore_errors=True); os.makedirs(inc); os.makedirs(lib)
cp=lambda s,d: subprocess.check_call(['cp','-rL',s,d])
cp(A+'/bionic/libc/include/.',inc)
cp(A+'/bionic/libc/kernel/uapi/.',inc)
cp(A+f'/bionic/libc/kernel/uapi/asm-{ABI}/.',inc)
cp(A+'/bionic/libc/kernel/android/uapi/.',inc)
for h in os.listdir('/usr/include/android/android'): 
    if not os.path.exists(inc+'/android/'+h): cp('/usr/include/android/android/'+h,inc+'/android/')
cp('/usr/include/android/jni.h',inc)
for d in('EGL','GLES','GLES2','GLES3','KHR'): cp('/usr/include/'+d,inc)
open(inc+'/android/log.h','w').write('''#pragma once
#include <stdarg.h>
#include <sys/cdefs.h>
__BEGIN_DECLS
typedef enum android_LogPriority { ANDROID_LOG_UNKNOWN=0, ANDROID_LOG_DEFAULT, ANDROID_LOG_VERBOSE, ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR, ANDROID_LOG_FATAL, ANDROID_LOG_SILENT } android_LogPriority;
int __android_log_write(int prio, const char* tag, const char* text);
int __android_log_print(int prio, const char* tag, const char* fmt, ...) __attribute__((__format__(printf, 3, 4)));
int __android_log_vprint(int prio, const char* tag, const char* fmt, va_list ap);
__END_DECLS
''')
open(inc+'/android/native_window.h','w').write('''#pragma once
#include <stdint.h>
#include <sys/cdefs.h>
__BEGIN_DECLS
enum { WINDOW_FORMAT_RGBA_8888=1, WINDOW_FORMAT_RGBX_8888=2, WINDOW_FORMAT_RGB_565=4 };
enum { AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM=1, AHARDWAREBUFFER_FORMAT_R8G8B8X8_UNORM=2, AHARDWAREBUFFER_FORMAT_R8G8B8_UNORM=3, AHARDWAREBUFFER_FORMAT_R5G6B5_UNORM=4 };
struct ANativeWindow; typedef struct ANativeWindow ANativeWindow;
void ANativeWindow_acquire(ANativeWindow* window);
void ANativeWindow_release(ANativeWindow* window);
int32_t ANativeWindow_getWidth(ANativeWindow* window);
int32_t ANativeWindow_getHeight(ANativeWindow* window);
int32_t ANativeWindow_getFormat(ANativeWindow* window);
int32_t ANativeWindow_setBuffersGeometry(ANativeWindow* window, int32_t width, int32_t height, int32_t format);
__END_DECLS
''')
# SDL asks the NDK helper cpufeatures only for NEON: always there on arm64, required by armeabi-v7a here
open(inc+'/cpu-features.h','w').write('''#pragma once
#include <stdint.h>
typedef enum { ANDROID_CPU_FAMILY_UNKNOWN=0, ANDROID_CPU_FAMILY_ARM=1, ANDROID_CPU_FAMILY_ARM64=4 } AndroidCpuFamily;
enum { ANDROID_CPU_ARM_FEATURE_NEON=1<<2 };
static inline AndroidCpuFamily android_getCpuFamily(void) { return sizeof(void*)==8 ? ANDROID_CPU_FAMILY_ARM64 : ANDROID_CPU_FAMILY_ARM; }
static inline uint64_t android_getCpuFeatures(void) { return ANDROID_CPU_ARM_FEATURE_NEON; }
''')
arches={'arm','arm64','x86','x86_64','riscv64'}
def syms(path):
    out=[]; glob=True; skipsec=False
    for l in open(path):
        code,_,com=l.partition('#'); code=code.strip(); tags=com.split()
        m=re.match(r'^(\w+)\s*\{',code)
        if m: glob=True; skipsec='PRIVATE' in m.group(1) or 'PLATFORM' in m.group(1) or 'platform-only' in tags or 'llndk' in tags and False; continue
        if code.startswith('}'): continue
        if code=='global:': glob=True; continue
        if code=='local:': glob=False; continue
        if not glob or skipsec or not code.endswith(';'): continue
        n=code[:-1].strip()
        if '*' in n: continue
        t=set(tags)
        if t&{'apex','platform-only','llndk','systemapi'} : continue
        if t&arches and ABI not in t: continue
        intro=0
        for x in tags:
            m=re.match(r'introduced(-(\w+))?=(\w+)',x)
            if m and (not m.group(2) or m.group(2)==ABI): 
                v=m.group(3); intro=int(v) if v.isdigit() else 999
        if intro>API: continue
        out.append((n,'var' in t))
    return out
def stub(so,s):
    with open(lib+'/s.s','w') as f:
        for n,var in s:
            if var: f.write(f'.data\n.globl {n}\n.type {n},%object\n.size {n},8\n{n}: .quad 0\n')
            else: f.write(f'.text\n.globl {n}\n.type {n},%function\n{n}: .long 0\n')
    tgt=T.replace('android','android'+str(API),1) if ABI=='arm64' else 'armv7a-linux-androideabi'+str(API)
    subprocess.check_call(['clang','--target='+tgt,'-c',lib+'/s.s','-o',lib+'/s.o'])
    subprocess.check_call(['ld.lld','-shared','-soname',so,'-o',f'{lib}/{so}',lib+'/s.o'])
    os.remove(lib+'/s.s'); os.remove(lib+'/s.o'); print(so,len(s))
stub('libc.so',syms(A+'/bionic/libc/libc.map.txt'))
stub('libm.so',syms(A+'/bionic/libm/libm.map.txt'))
stub('libdl.so',syms(A+'/bionic/libdl/libdl.map.txt'))
stub('libandroid.so',syms(A+'/base/native/android/libandroid.map.txt'))
stub('liblog.so',[(n,False) for n in('__android_log_write','__android_log_print','__android_log_vprint','__android_log_assert')])
for so,h in(('libEGL.so','EGL/egl.h'),('libGLESv2.so','GLES2/gl2.h')):
    t=open(inc+'/'+h).read(); stub(so,[(n,False) for n in sorted(set(re.findall(r'(?:EGLAPIENTRY|GL_APIENTRY)\s+(\w+)\s*\(',t)))])
C=A+'/bionic/libc'
tgt='aarch64-linux-android'+str(API) if ABI=='arm64' else 'armv7a-linux-androideabi'+str(API)
fl=['clang','--target='+tgt,'-nostdlibinc','-isystem',inc,'-I'+C,'-I'+C+'/include','-I'+C+'/private','-fPIC','-O2','-c']
subprocess.check_call(fl+[C+'/arch-common/bionic/crtbegin_so.c','-o',lib+'/crtbegin_so.o'])
open(lib+'/e.s','w').write('.section .note.GNU-stack,"",%progbits\n'+('.section .eh_frame,"a",%progbits\n.balign 4\n.zero 4\n' if ABI=='arm64' else ''))
subprocess.check_call(['clang','--target='+tgt,'-c',lib+'/e.s','-o',lib+'/crtend_so.o']); os.remove(lib+'/e.s')
open(R+'/libc.txt','w').write(f'include_dir={inc}\nsys_include_dir={inc}\ncrt_dir={lib}\nmsvc_lib_dir=\nkernel32_lib_dir=\ncc_dir={lib}\ndarwin_sdk_dir=\n')
# only for CMake's test programs, which are linked but never run
open(lib+'/b.c','w').write('int main(); void _start(void){ main(); }')
subprocess.check_call(['clang','--target='+tgt,'-fPIC','-c',lib+'/b.c','-o',lib+'/crtbegin_dynamic.o']); os.remove(lib+'/b.c')
shutil.copy(lib+'/crtend_so.o',lib+'/crtend_android.o')
