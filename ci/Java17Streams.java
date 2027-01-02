/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Changes java.io.ObjectStreamClass of OpenJDK when java.base is built
 * (ci/java17-classes.sh). JAmiga for Java 1.4 (up to 1.4.3) computed another
 * serialVersionUID than the JDK for an interface without methods, and wrote it
 * into files, such as the printer settings of jEdit. Such a number says nothing
 * about an interface, it has no data: it is ignored, as the one of an array.
 * Usage: java --add-exports java.base/jdk.internal.org.objectweb.asm=ALL-UNNAMED
 *   ci/Java17Streams.java CLASSFILE
 */
import java.nio.file.*;
import jdk.internal.org.objectweb.asm.*;

public class Java17Streams {
    static int found;

    public static void main(String[] args) throws Exception {
        Path file = Path.of(args[0]);
        ClassReader in = new ClassReader(Files.readAllBytes(file));
        ClassWriter out = new ClassWriter(in, ClassWriter.COMPUTE_MAXS);
        in.accept(new ClassVisitor(Opcodes.ASM8, out) {
            @Override
            public MethodVisitor visitMethod(int access, String name, String desc, String sig, String[] ex) {
                MethodVisitor to = super.visitMethod(access, name, desc, sig, ex);
                if (!name.equals("initNonProxy")) return to;
                return new MethodVisitor(Opcodes.ASM8, to) {
                    @Override
                    public void visitMethodInsn(int op, String owner, String name, String desc, boolean itf) {
                        boolean here = name.equals("isArray");
                        if (here) super.visitInsn(Opcodes.DUP);
                        super.visitMethodInsn(op, owner, name, desc, itf);
                        if (!here) return;
                        // cl.isArray() | cl.isInterface()
                        super.visitInsn(Opcodes.SWAP);
                        super.visitMethodInsn(op, owner, "isInterface", desc, false);
                        super.visitInsn(Opcodes.IOR);
                        found++;
                    }
                };
            }
        }, 0);
        if (found != 1) throw new Error("ObjectStreamClass has changed: " + found);
        Files.write(file, out.toByteArray());
    }
}
