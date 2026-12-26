import org.objectweb.asm.*; import java.io.*; import java.util.*; import java.util.zip.*;
public class Patch {
  // class|m|access|name|desc   or class|f|access|name|desc|value (taken from core/api/current.txt)
  static String[] ADD={
   "android/content/res/Configuration|m|1|getLocales|()Landroid/os/LocaleList;","android/content/ClipboardManager|m|1|clearPrimaryClip|()V",
   "android/view/InputDevice|m|1|getVibratorManager|()Landroid/os/VibratorManager;","android/view/InputDevice|f|25|SOURCE_MOUSE_RELATIVE|I|131076",
   "android/view/MotionEvent|f|25|AXIS_RELATIVE_X|I|27","android/view/MotionEvent|f|25|AXIS_RELATIVE_Y|I|28",
   "android/view/View|m|1|onResolvePointerIcon|(Landroid/view/MotionEvent;I)Landroid/view/PointerIcon;","android/view/View|m|1|requestPointerCapture|()V","android/view/View|m|1|releasePointerCapture|()V","android/view/View|m|1|setPointerIcon|(Landroid/view/PointerIcon;)V","android/view/View|m|1|onCapturedPointerEvent|(Landroid/view/MotionEvent;)Z",
   "android/view/WindowInsets|m|1|getInsets|(I)Landroid/graphics/Insets;","android/os/Vibrator|m|1|vibrate|(Landroid/os/VibrationEffect;)V",
   "android/view/WindowManager$LayoutParams|f|1|layoutInDisplayCutoutMode|I|","android/view/WindowManager$LayoutParams|f|25|LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS|I|3"};
  public static void main(String[] a) throws Exception {
    ZipInputStream in=new ZipInputStream(new FileInputStream(a[0])); ZipOutputStream out=new ZipOutputStream(new FileOutputStream(a[1])); ZipEntry e;
    while((e=in.getNextEntry())!=null){ byte[] b=in.readAllBytes(); String n=e.getName();
      if(n.endsWith(".class")){ String c=n.substring(0,n.length()-6); List<String[]> l=new ArrayList<>(); for(String s:ADD){String[] p=s.split("\\|",-1); if(p[0].equals(c)) l.add(p);}
        if(!l.isEmpty()){ ClassReader r=new ClassReader(b); ClassWriter w=new ClassWriter(r,0);
          r.accept(new ClassVisitor(Opcodes.ASM9,w){ Set<String> have=new HashSet<>();
            public MethodVisitor visitMethod(int x,String m,String d,String s,String[] ex){have.add(m+d);return super.visitMethod(x,m,d,s,ex);}
            public FieldVisitor visitField(int x,String m,String d,String s,Object v){have.add(m+d);return super.visitField(x,m,d,s,v);}
            public void visitEnd(){ if(c.equals("android/view/WindowInsets")) cv.visitInnerClass("android/view/WindowInsets$Type","android/view/WindowInsets","Type",25);
              for(String[] p:l){ if(have.contains(p[3]+p[4])) continue; int x=Integer.parseInt(p[2]);
                if(p[1].equals("m")){ MethodVisitor m=cv.visitMethod(x,p[3],p[4],null,null); m.visitCode(); m.visitInsn(Opcodes.ACONST_NULL); m.visitInsn(Opcodes.ATHROW); m.visitMaxs(1,5); m.visitEnd(); }
                else cv.visitField(x,p[3],p[4],null,p[5].isEmpty()?null:Integer.valueOf(p[5])).visitEnd(); }
              super.visitEnd(); } },0); b=w.toByteArray(); } }
      out.putNextEntry(new ZipEntry(n)); out.write(b); out.closeEntry(); }
    File root=new File(a[2]); Deque<File> q=new ArrayDeque<>(); q.add(root);
    while(!q.isEmpty()){ File f=q.poll(); if(f.isDirectory()){ q.addAll(Arrays.asList(f.listFiles())); continue; }
      out.putNextEntry(new ZipEntry(root.toPath().relativize(f.toPath()).toString())); out.write(java.nio.file.Files.readAllBytes(f.toPath())); out.closeEntry(); }
    out.close(); } }
